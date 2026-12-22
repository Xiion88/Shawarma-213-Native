#include "../src/caisse.hpp"
#include <cassert>
#include <iostream>
#include <cstdio>
#include <chrono>
using namespace pos;
int main() {
 const char* p="tests/isolated-test.db"; std::remove(p);
 auto ps=catalogue("assets/produits.csv");
 assert(ps.size()==21); Money sum=0;for(auto& x:ps)sum+=x.price;assert(sum==11300);
 std::string id;
 {
 Caisse c(p);c.seed(ps);id=c.open();c.changeQty(id,"M001","",1);c.changeQty(id,"M001","",1);assert(c.total(id)==700);c.changeQty(id,"M001","",-1);assert(c.total(id)==350);c.changeQty(id,"M001","",1);c.service(id,"A emporter");}
 {
 Caisse c(p);assert(c.active()==id&&c.total(id)==700&&c.service(id)=="A emporter");try{c.pay(id,699);assert(false);}catch(const std::runtime_error&){}assert(c.count()==0);
 auto r=c.pay(id,1000);assert(r.change==300&&c.count()==1);auto r2=c.pay(id,1000);assert(r2.change==300&&c.count()==1);
 auto a=c.open();for(auto& x:ps)c.changeQty(a,x.id,"",1);assert(c.total(a)==11300);c.hold(a);
 auto b=c.open();c.changeQty(b,"M009","Frites",1);c.changeQty(b,"M009","Frites",1);c.changeQty(b,"M009","Riz",1);c.changeQty(b,"M009","Riz",1);assert(c.lines(b).size()==2&&c.total(b)==1800);assert(c.pay(b,2000).change==200);
 c.resume(a);assert(c.total(a)==11300);c.cancel(a);assert(c.count()==2&&c.sales()==2500);
 }
 {Caisse c(p);assert(c.count()==2&&c.sales()==2500);}
 std::remove(p);Caisse c(p);c.seed(ps);
 auto start=std::chrono::steady_clock::now();
 for(int i=0;i<3000;++i){auto a=c.open();c.changeQty(a,"M006","",1);auto r=c.pay(a,1000);assert(r.change==350);}
 auto t=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
 assert(c.count()==3000&&c.sales()==1950000);
 std::cout<<"PASS catalogue 21 / 11300 DA; quantites +/-, restauration du ticket, service, montant insuffisant, monnaie, idempotence, attente/reprise/annulation, variantes, persistance.\n";
 std::cout<<"PASS 3000 tickets / 1950000 DA; duree machine Linux "<<t<<" ms (pas le WavePOS).\n";
}
