#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){
 const char* path="/tmp/shawarma-admin19.db";std::remove(path);
 Caisse seller(path);seller.openVendorSession();assert(!seller.isAdmin());assert(seller.userName()=="Vendeur local");
 seller.setupAdmin("admin","ancien-123");seller.openVendorSession();bool denied=false;
 try{seller.setVendorName("Yacine");}catch(...){denied=true;}assert(denied);
 Caisse admin(path);admin.login("admin","ancien-123");admin.setVendorName("Yacine");
 seller.openVendorSession();assert(seller.userName()=="Yacine");assert(!seller.isAdmin());
 bool refused=false;try{Caisse bad(path);bad.login("admin","autre-123");bad.changeOwnAdminPassword("nouveau-456");}catch(...){refused=true;}assert(refused);
 admin.changeOwnAdminPassword("nouveau-456");refused=false;try{Caisse old(path);old.login("admin","ancien-123");}catch(...){refused=true;}assert(refused);
 Caisse fresh(path);fresh.login("admin","nouveau-456");assert(fresh.isAdmin());assert(fresh.config("vendor_name")=="Yacine");fresh.openVendorSession();assert(fresh.userName()=="Yacine");assert(!fresh.isAdmin());
 std::cout<<"OK : nom vendeur protégé et persistant; ancien mot de passe refusé après modification; nouveau accepté.\n";
}
