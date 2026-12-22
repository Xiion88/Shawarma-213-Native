#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){const char *dbp="tests/isolated-complete.db",*bkp="tests/isolated-backup.db",*safe="tests/isolated-safety.db";for(auto f:{dbp,bkp,safe})std::remove(f);Caisse c(dbp);c.seed(catalogue("assets/produits.csv"));c.setupAdmin("admin","Test_Password_123");c.login("admin","Test_Password_123");
auto pid=c.saveProduct("","Plat test","Box & Plats",400,true);assert(!pid.empty());c.setComponent(pid,"stock","S01",200);
auto pack=c.saveProduct("","Pack test","Promotions",1000,true);c.setComponent(pack,"product",pid,3);c.setComponent(pack,"stock","S09",250);c.setComponent(pack,"product","M020",2);
c.purchase("TEST","0","P1",{{"S01",1,2000,800},{"S09",1,1000,500},{"M020",1,6,360}},0);
auto o=c.open();c.changeQty(o,pack,"",1);c.pay(o,1000);assert(c.total(o)==1000&&c.stockQty("S01")==1400&&c.stockQty("S09")==750&&c.stockQty("M020")==4);c.pay(o,1000);assert(c.stockQty("S01")==1400&&c.count()==1);
c.saveProduct(pack,"Pack test","Promotions",1100,true);assert(c.total(o)==1000);c.saveProduct(pid,"Plat test","Box & Plats",450,false);assert(c.products().size()==22);assert(c.allProducts().size()==23);
c.backup(bkp);c.saveProduct(pack,"Pack test","Promotions",1500,true);auto n=c.open();c.changeQty(n,pack,"",1);c.pay(n,1500);assert(c.count()==2);c.restore(bkp,safe);assert(!c.authenticated());c.login("admin","Test_Password_123");assert(c.count()==1&&c.stockQty("S01")==1400);Caisse safety(safe);safety.login("admin","Test_Password_123");assert(safety.count()==2);
std::cout<<"PASS prix historiques, pack fixe, recettes et boissons, déduction unique, désactivation sans perte, sauvegarde/restauration validées et sauvegarde de sécurité.\n";}
