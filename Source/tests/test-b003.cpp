#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){
 assert(readQty("2,5","g")==2500 && readQty("0.125","ml")==125 && readQty("100","unité")==100);
 assert(showQty(2500,"g")=="2,5" && showQty(-125,"ml")=="-0,125" && displayUnit("g")=="kg");
 for(auto bad:{"-1","1,2345","1.2.3","abc"}){try{readQty(bad,"g");assert(false);}catch(const std::runtime_error&){}}
 auto p="tests/isolated-b003.db";std::remove(p);Caisse c(p);c.seed(catalogue("assets/produits.csv"));
 auto l=directPurchase({"S08","Pommes de terre","g",0},readQty("2,5","g"),80);assert(l.packs*l.size==2500&&l.packs*l.price==200);
 auto b=directPurchase({"S02","Huile","ml",0},readQty("1,5","ml"),150);assert(b.packs*b.size==1500&&b.price==225);
 auto id=c.purchase("TEST","000","003",{l,b,{"S15",3,100,200}},1025);
 assert(c.stockQty("S08")==2500&&c.stockQty("S02")==1500&&c.stockQty("S15")==300&&c.purchases()[0].paid==1025);
 c.adjustment("S08",500,"entree","test");c.adjustment("S08",-250,"sortie","test");assert(c.stockQty("S08")==2750&&c.movements("S08").size()==3);
 try{c.adjustment("S08",250,"sortie","test");assert(false);}catch(const std::runtime_error&){}
 std::vector<std::string> pending; for(int i=0;i<12;i++){auto o=c.open();c.changeQty(o,"M001","",1);c.hold(o);pending.push_back(o);}
 assert(c.pending()==pending);c.cancel(pending[6]);assert(c.pending().size()==11&&c.count()==0);auto active=c.open();c.resume(pending[10]);assert(c.active()==pending[10]);c.pay(pending[10],350);assert(c.pending().size()==10&&c.count()==1&&c.journal()[0].number==1);
 std::cout<<"PASS conversions kg/L, réception directe, pack 100 unités, montants payés, entrée/sortie et historique, 12 commandes en attente, reprise/annulation sans fausse vente.\n";
}
