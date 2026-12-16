#include "password.h"
#include <sodium.h>
#include <stdexcept>

// подготавливаем библиотеку хеширования
void initHash()
{
    if (sodium_init() < 0)
    {
        throw std::runtime_error("Не удалось запустить библиотеку хеширования");
    }
}

// получаем хеш с солью и параметрами Argon2id
std::string hashPassword(const std::string &password)
{
    std::string hash(crypto_pwhash_STRBYTES, '\0');
    unsigned long long operations = crypto_pwhash_OPSLIMIT_INTERACTIVE;
    size_t memory = crypto_pwhash_MEMLIMIT_INTERACTIVE;
    int algorithm = crypto_pwhash_ALG_ARGON2ID13;
    if (crypto_pwhash_str_alg(hash.data(), password.data(), password.size(), operations, memory, algorithm) != 0)
    {
        throw std::runtime_error("Не удалось обработать пароль");
    }
    return std::string(hash.data());
}

// сравниваем введённый пароль с сохранённым хешем
bool verifyPassword(const std::string &password, const std::string &hash)
{
    return crypto_pwhash_str_verify(hash.data(), password.data(), password.size()) == 0;
}
