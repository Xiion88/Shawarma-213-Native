#pragma once
#include <string>
#include <array>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif
namespace pos {
inline constexpr int rounds=600000;
inline std::string hex(const unsigned char* a,size_t n){const char* h="0123456789abcdef";std::string s;for(size_t i=0;i<n;i++){s+=h[a[i]>>4];s+=h[a[i]&15];}return s;}
inline std::vector<unsigned char> unhex(const std::string& s){if(s.size()%2)throw std::runtime_error("Données d'authentification invalides");std::vector<unsigned char> a;auto nib=[](char c)->int{if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;throw std::runtime_error("Données d'authentification invalides");};for(size_t i=0;i<s.size();i+=2)a.push_back((unsigned char)(nib(s[i])*16+nib(s[i+1])));return a;}
inline std::string salt(){std::array<unsigned char,16> a{};
#ifdef _WIN32
 if(BCryptGenRandom(nullptr,a.data(),(ULONG)a.size(),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)throw std::runtime_error("Générateur sécurisé indisponible");
#else
 if(RAND_bytes(a.data(),(int)a.size())!=1)throw std::runtime_error("Générateur sécurisé indisponible");
#endif
 return hex(a.data(),a.size());}
inline std::string digest(const std::string& password,const std::string& sh,int iterations=rounds){if(iterations<100000||iterations>2000000)throw std::runtime_error("Paramètre d'authentification invalide");auto st=unhex(sh);if(st.size()!=16)throw std::runtime_error("Sel invalide");std::array<unsigned char,32> out{};
#ifdef _WIN32
 BCRYPT_ALG_HANDLE alg=nullptr;if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG)!=0)throw std::runtime_error("Service de sécurité indisponible");
 auto ret=BCryptDeriveKeyPBKDF2(alg,(PUCHAR)password.data(),(ULONG)password.size(),st.data(),(ULONG)st.size(),(ULONGLONG)iterations,out.data(),(ULONG)out.size(),0);BCryptCloseAlgorithmProvider(alg,0);if(ret!=0)throw std::runtime_error("Service de sécurité indisponible");
#else
 if(PKCS5_PBKDF2_HMAC(password.data(),(int)password.size(),st.data(),(int)st.size(),iterations,EVP_sha256(),(int)out.size(),out.data())!=1)throw std::runtime_error("Service de sécurité indisponible");
#endif
 return hex(out.data(),out.size());}
inline bool constantSame(const std::string& a,const std::string& b){if(a.size()!=b.size())return false;unsigned diff=0;for(size_t i=0;i<a.size();i++)diff|=(unsigned char)a[i]^(unsigned char)b[i];return diff==0;}
}
