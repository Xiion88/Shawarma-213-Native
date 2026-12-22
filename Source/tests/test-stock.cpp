#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){const char*p="tests/isolated-stock.db";std::remove(p);Caisse c(p);c.seed(catalogue("assets/produits.csv"));auto id=c.purchase("Fournisseur test","000","BON001",{{"M020",3,6,300},{"S01",2,1000,500}},500);assert(c.stockQty("M020")==18&&c.stockQty("S01")==2000);assert(c.purchases()[0].total==1900&&c.purchases()[0].paid==500);
try{c.purchase("Fournisseur test","000","BON001",{{"M020",3,6,300}},0);assert(false);}catch(const std::runtime_error&){}assert(c.stockQty("M020")==18);c.settle(id,400);assert(c.purchases()[0].paid==900&&c.stockQty("M020")==18);
c.adjustment("S01",-300,"consommation","test");c.adjustment("S01",-50,"perte","test");assert(c.stockQty("S01")==1650);
auto a=c.open();c.changeQty(a,"M020","",1);c.changeQty(a,"M020","",1);c.hold(a);assert(c.stockQty("M020")==18);c.resume(a);auto r=c.pay(a,500);assert(r.change==300&&c.stockQty("M020")==16);c.pay(a,500);assert(c.stockQty("M020")==16&&c.count()==1);assert(c.journal()[0].number==1);
auto b=c.open();c.changeQty(b,"M001","",1);c.pay(b,500);assert(c.journal()[0].number==2&&c.journal()[1].number==1);
std::cout<<"PASS achat multi-lignes, conversion fardeau, doublon, crédit/règlement, consommation/perte, vente boisson atomique, attente, numéros séquentiels, aucune vente dupliquée.\n";}
