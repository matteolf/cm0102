#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <wchar.h>

int wmain(int argc, wchar_t **argv)
{
    static const wchar_t hex[] = L"0123456789abcdef";
    unsigned char block[65536], digest[32];
    wchar_t actual[65];
    BCRYPT_ALG_HANDLE algorithm = NULL;
    BCRYPT_HASH_HANDLE hash = NULL;
    int result = 1;

    if (argc != 3 || wcslen(argv[2]) != 64)
        return result;

    FILE *setup = _wfopen(argv[1], L"rb");
    if (!setup)
        return result;

    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) != 0 ||
        BCryptCreateHash(algorithm, &hash, NULL, 0, NULL, 0, 0) != 0)
        goto cleanup;

    size_t count;
    while ((count = fread(block, 1, sizeof block, setup)) != 0) {
        if (BCryptHashData(hash, block, (ULONG)count, 0) != 0)
            goto cleanup;
    }
    if (ferror(setup) || BCryptFinishHash(hash, digest, sizeof digest, 0) != 0)
        goto cleanup;

    for (size_t i = 0; i < sizeof digest; ++i) {
        actual[i * 2] = hex[digest[i] >> 4];
        actual[i * 2 + 1] = hex[digest[i] & 15];
    }
    actual[64] = L'\0';
    result = wcscmp(actual, argv[2]) != 0;

cleanup:
    if (hash)
        BCryptDestroyHash(hash);
    if (algorithm)
        BCryptCloseAlgorithmProvider(algorithm, 0);
    fclose(setup);
    return result;
}
