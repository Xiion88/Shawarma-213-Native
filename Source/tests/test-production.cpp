#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){
 const char* p="/tmp/shawarma-production20.db",*legacy="/tmp/shawarma-test-incompatible20.db",*safety="/tmp/shawarma-production-safety20.db";std::remove(p);std::remove(legacy);std::remove(safety);
 Caisse c(p);c.seed(catalogue("assets/produits.csv"));assert(c.count()==0);assert(c.products().size()==21);Money total=0;for(auto&p:c.products())total+=p.price;assert(total==11300);
 c.openVendorSession();auto order=c.open();c.changeQty(order,"M001","",1);c.changeQty(order,"M001","",1);c.changeQty(order,"M006","",1);c.changeQty(order,"M020","",1);c.changeQty(order,"M020","",1);assert(c.total(order)==1550);assert(c.count()==0);
 c.setupAdmin("admin","production-test-only");c.login("admin","production-test-only");c.backup(safety);
 sqlite3* old=nullptr;assert(sqlite3_open(legacy,&old)==SQLITE_OK);assert(sqlite3_exec(old,"PRAGMA application_id=1397248307; PRAGMA user_version=12;",nullptr,nullptr,nullptr)==SQLITE_OK);sqlite3_close(old);
 bool denied=false;try{c.restore(legacy,safety);}catch(...){denied=true;}assert(denied);denied=false;try{Caisse wrong(legacy);}catch(...){denied=true;}assert(denied);
 std::cout<<"OK : base production vide, 21 produits total 11300 DA, panier 1550 DA, aucune vente de test, sauvegarde test refusée.\n";
}
