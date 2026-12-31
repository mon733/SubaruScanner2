
#!/usr/bin/env python3

"""
Usage:
    python ssm4_decrypt.py DiagTool.xml
    python ssm4_decrypt.py 12020_DTC.xml
    python ssm4_decrypt.py DiagTool.xml -o DiagTool_decrypted.xml
"""

import argparse
import hashlib
import sys
from pathlib import Path

from Crypto.Cipher import AES
from Crypto.Util.Padding import unpad


DENSO_STRING = (
    b"Copyright (C) DENSO CORPORATION.  All rights reserved."
)

FUJI_STRING = (
    b"Copyright (C) Fuji Heavy Industries Ltd.  All rights reserved."
)


def hex_dump(label, data):
    print(f"\n{label} ({len(data)} bytes):")
    print(data.hex(" ").upper())


def transform_strings():
    """
    Reproduce the byte operations in CCryptDstx_InitKey.
    ^ Function I found in ghidra. named it to this ^ 

    Stack layout:
        EBP-0x84 : local_84
        EBP-0x80 : Fuji string
        EBP-0x7c : acStack_7c
        EBP-0x6c : local_6c (IV begins here)
        EBP-0x43 : local_43
        EBP-0x40 : DENSO string

    The apparent local variables overlap. A single memory array
    reproduces the original stack accesses.
    """

    # Memory covering EBP-0x84 through EBP-0x01.
    STACK_BASE = -0x84
    memory = bytearray(0x84)

    def write_stack(address, data):
        start = address - STACK_BASE
        memory[start:start + len(data)] = data

    def read_byte(address):
        return memory[address - STACK_BASE]

    def write_byte(address, value):
        memory[address - STACK_BASE] = value & 0xFF

    def add_byte(address, value):
        write_byte(address, read_byte(address) + value)

    # Copy the strings, including their terminating NUL bytes.
    write_stack(-0x40, DENSO_STRING + b"\x00")
    write_stack(-0x80, FUJI_STRING + b"\x00")

    # Original loop:
    # uVar4 = 0; uVar4 < 0x37; uVar4 += 5
    # pcVar8 = local_43; pcVar8 -= 5
    u = 0
    pc = -0x43

    while u < 0x37:

        # cVar1 = local_40[u]
        c1 = read_byte(-0x40 + u)

        # local_84[u + 4] += cVar1
        add_byte(-0x84 + u + 4, c1)

        # cVar2 = pcVar8[1]
        c2 = read_byte(pc + 1)

        # cVar3 = local_40[u + 1]
        c3 = read_byte(-0x40 + u + 1)

        # local_84[u + 5] += cVar3
        add_byte(-0x84 + u + 5, c3)

        # local_40[u] = cVar2 + cVar1
        write_byte(-0x40 + u, c2 + c1)

        # cVar1 = *pcVar8
        c1 = read_byte(pc)

        # cVar2 = local_40[u + 2]
        c2 = read_byte(-0x40 + u + 2)

        # acStack_7c[u - 2] += cVar2
        add_byte(-0x7C + u - 2, c2)

        # local_40[u + 1] = cVar1 + cVar3
        write_byte(-0x40 + u + 1, c1 + c3)

        # cVar1 = pcVar8[-1]
        c1 = read_byte(pc - 1)

        # cVar3 = local_40[u + 3]
        c3 = read_byte(-0x40 + u + 3)

        # acStack_7c[u - 1] += cVar3
        add_byte(-0x7C + u - 1, c3)

        # local_40[u + 2] = cVar1 + cVar2
        write_byte(-0x40 + u + 2, c1 + c2)

        # cVar1 = pcVar8[-2]
        c1 = read_byte(pc - 2)

        # cVar2 = local_40[u + 4]
        c2 = read_byte(-0x40 + u + 4)

        # acStack_7c[u] += cVar2
        add_byte(-0x7C + u, c2)

        # local_40[u + 3] = cVar1 + cVar3
        write_byte(-0x40 + u + 3, c1 + c3)

        # local_40[u + 4] = pcVar8[-3] + cVar2
        write_byte(
            -0x40 + u + 4,
            read_byte(pc - 3) + c2
        )

        u += 5
        pc -= 5

    # Extract the buffers after transformation.
    denso = bytes(
        read_byte(-0x40 + i)
        for i in range(len(DENSO_STRING) + 1)
    )

    fuji = bytes(
        read_byte(-0x80 + i)
        for i in range(len(FUJI_STRING) + 1)
    )

    return denso, fuji



def derive_cryptoapi_aes256_key(sha1_digest):
    """
    CryptoAPI AES-256 derivation from SHA-1.
    """

    if len(sha1_digest) != 20:
        raise ValueError("Expected a 20-byte SHA-1 digest")

    block1 = bytearray([0x36] * 64)
    block2 = bytearray([0x5C] * 64)

    for i, value in enumerate(sha1_digest):
        block1[i] ^= value
        block2[i] ^= value

    hash1 = hashlib.sha1(block1).digest()
    hash2 = hashlib.sha1(block2).digest()

    derived = hash1 + hash2
    return derived[:32], hash1, hash2

def initialize_key():
    # Reproduce the custom transformation.
    denso, fuji = transform_strings()

    # CryptHashData(local_40 + 2, 0x28)
    hash_input = denso[2:2 + 0x28]

    if len(hash_input) != 40:
        raise ValueError("Unexpected SHA-1 input length")

    digest = hashlib.sha1(hash_input).digest()

    # CryptoAPI CryptDeriveKey(CALG_AES_256).
    key, hash1, hash2 = derive_cryptoapi_aes256_key(digest)

    # CryptSetKeyParam(KP_IV, local_6c, 0)
    # local_6c is EBP-0x6c, which is 20 bytes into Fuji.
    iv = fuji[20:36]

    if len(iv) != AES.block_size:
        raise ValueError("Invalid IV length")

    print("=== SSM4 Key Initialization ===")

    hex_dump("Transformed DENSO string", denso)
    hex_dump("Transformed Fuji string", fuji)
    hex_dump("SHA-1 input", hash_input)
    hex_dump("SHA-1 digest", digest)

    hex_dump("CryptoAPI derivation hash 1", hash1)
    hex_dump("CryptoAPI derivation hash 2", hash2)
    hex_dump("AES-256 key", key)
    hex_dump("AES IV", iv)

    return key, iv


def decrypt_file(input_path, output_path=None):
    input_path = Path(input_path)

    if not input_path.is_file():
        raise FileNotFoundError(input_path)

    encrypted = input_path.read_bytes()

    print(f"\nInput: {input_path}")
    print(f"Encrypted size: {len(encrypted)} bytes")

    if not encrypted:
        raise ValueError("Input file is empty")

    if len(encrypted) % AES.block_size != 0:
        raise ValueError(
            "Ciphertext size is not a multiple of 16 bytes. "
            "Check whether the input is the raw encrypted file."
        )

    key, iv = initialize_key()

    cipher = AES.new(key, AES.MODE_CBC, iv)
    decrypted = cipher.decrypt(encrypted)

    # CryptoAPI uses PKCS5_PADDING (equivalent to PKCS#7
    # for AES's 16-byte block size).
    try:
        plaintext = unpad(decrypted, AES.block_size)
    except ValueError:
        print("\nERROR: Invalid PKCS padding.")
        print("Possible causes:")
        print("- Incorrect key derivation")
        print("- Incorrect IV")
        print("- Incorrect input file")
        print("- Additional file framing or preprocessing")

        hex_dump("First decrypted bytes (before unpadding)",
                 decrypted[:64])

        return False

    if output_path is None:
        output_path = input_path.with_name(
            input_path.stem + "_decrypted" + input_path.suffix
        )

    output_path = Path(output_path)
    output_path.write_bytes(plaintext)

    print("\n=== Decryption successful ===")
    print(f"Output: {output_path}")
    print(f"Decrypted size: {len(plaintext)} bytes")

    hex_dump("First 32 plaintext bytes", plaintext[:32])

    if plaintext.startswith(b"\xEF\xBB\xBF"):
        print("UTF-8 BOM: present")
    else:
        print("UTF-8 BOM: not present")

    if plaintext.lstrip(b"\xEF\xBB\xBF \t\r\n").startswith(b"<"):
        print("XML-like content: detected")
    else:
        print("XML-like content: not immediately detected")

    return True


def main():
    parser = argparse.ArgumentParser(
        description="Decrypt Subaru SSM4 encrypted database files."
    )

    parser.add_argument(
        "input",
        help="Encrypted input file"
    )

    parser.add_argument(
        "-o", "--output",
        help="Output filename (optional)"
    )

    args = parser.parse_args()

    try:
        success = decrypt_file(args.input, args.output)
        sys.exit(0 if success else 1)

    except Exception as exc:
        print(f"\nError: {exc}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
