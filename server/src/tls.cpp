#include "tls.h"
#include <openssl/x509.h>
#include <openssl/evp.h>
#include <openssl/err.h>

bool matchingTlsKey(const unsigned char *certData, long certSize, const unsigned char *keyData, long keySize)
{
    if (!certData || !keyData || certSize <= 0 || keySize <= 0)
    {
        return false;
    }

    X509 *certificate = d2i_X509(nullptr, &certData, certSize);
    EVP_PKEY *key = d2i_AutoPrivateKey(nullptr, &keyData, keySize);
    bool matches = false;
    if (certificate && key)
    {
        EVP_PKEY_CTX *context = EVP_PKEY_CTX_new(key, nullptr);
        if (context)
        {
            matches = EVP_PKEY_check(context) == 1 && X509_check_private_key(certificate, key) == 1;
            EVP_PKEY_CTX_free(context);
        }
    }

    EVP_PKEY_free(key);
    X509_free(certificate);
    ERR_clear_error();
    return matches;
}
