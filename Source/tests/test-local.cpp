#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){
 const char* a="/tmp/shawarma-local-a18.db",*b="/tmp/shawarma-local-b18.db",*c="/tmp/shawarma-local-c18.db";
 std::remove(a);std::remove(b);std::remove(c);
 Caisse v(a);v.openVendorSession();assert(!v.isAdmin());assert(v.userName()=="Vendeur local");auto o=v.open();
 bool denied=false;try{v.setSetting("night",1);}catch(...){denied=true;}assert(denied);
 v.backup(b,true);assert(v.needsSetup());
 v.setupAdmin("admin","secret-admin-18");v.openVendorSession();
 denied=false;try{Caisse bad(a);bad.login("admin","mot-de-passe-invalide");}catch(...){denied=true;}assert(denied);assert(!v.isAdmin());
 Caisse admin(a);admin.login("admin","secret-admin-18");assert(admin.isAdmin());assert(admin.open()==o);
 admin.setSetting("night",1);admin.createVendor("vendeur","vendeur-test-18");
 Caisse namedSeller(a);namedSeller.login("vendeur","vendeur-test-18");assert(!namedSeller.isAdmin());
 admin.openVendorSession();assert(!admin.isAdmin());denied=false;try{admin.setConfig("auto_print","1");}catch(...){denied=true;}assert(denied);
 Caisse again(a);again.login("admin","secret-admin-18");assert(again.open()==o);again.restore(b,c,true);again.openVendorSession();assert(!again.isAdmin());assert(again.needsSetup());assert(again.open()==o);
 std::cout<<"OK: vendeur direct, accès Admin par mot de passe, refus mauvais mot de passe et droits vendeur, ancien ticket et restauration conservés.\n";
}
