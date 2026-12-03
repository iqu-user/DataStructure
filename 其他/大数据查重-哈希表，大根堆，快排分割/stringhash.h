#ifndef STRINGHASH_H
#define STRINGHASH_H

#include <string>

// BKDR¹şÏ£
inline unsigned int BKDRHash(const char* str)
{
    unsigned int seed = 131; // 31 131 1313 13131 131313 etc.
    unsigned int hash = 0;
    while (*str)
    {
        hash = hash * seed + static_cast<unsigned char>(*str++);
    }
    return hash;
}

inline unsigned int BKDRHash(const std::string& str)
{
    return BKDRHash(str.c_str());
}

// RS¹şÏ£
inline unsigned int RSHash(const char* str)
{
    unsigned int b = 378551;
    unsigned int a = 63689;
    unsigned int hash = 0;
    while (*str)
    {
        hash = hash * a + static_cast<unsigned char>(*str++);
        a *= b;
    }
    return hash;
}

inline unsigned int RSHash(const std::string& str)
{
    return RSHash(str.c_str());
}

// AP¹şÏ£
inline unsigned int APHash(const char* str)
{
    unsigned int hash = 0;
    int i = 0;
    for (i = 0; str[i] != '\0'; ++i)
    {
        if ((i & 1) == 0)
        {
            hash ^= ((hash << 7) ^ static_cast<unsigned char>(str[i]) ^ (hash >> 3));
        }
        else
        {
            hash ^= (~((hash << 11) ^ static_cast<unsigned char>(str[i]) ^ (hash >> 5)));
        }
    }
    return hash;
}

inline unsigned int APHash(const std::string& str)
{
    return APHash(str.c_str());
}

#endif // STRINGHASH_H
