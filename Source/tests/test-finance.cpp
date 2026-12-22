#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){
 const char*p="tests/isolated-finance.db";std::remove(p);Caisse c(p);c.seed(catalogue("assets/produits.csv"));
 c.startCash(2000);auto id=c.cashSession().id;assert(c.cashSession().expected()==2000);
 c.purchase("test","000","A",{{"S02",4,5000,650},{"M020",1,6,360}},2500);
 assert(c.stockQty("S02")==20000&&c.purchases()[0].total==2960&&c.purchases()[0].paid==2500);
 c.adjustment("S02",-5000,"sortie","usage"); auto b=c.bilan(c.localDate(),c.localDate());assert(b.costCents==65000&&b.purchases==2960);
 auto o=c.open();c.changeQty(o,"M001","",1);c.changeQty(o,"M020","",1);c.pay(o,500);assert(c.cashSession().sales==450&&c.stockQty("M020")==5);
 c.expense("Transport",150,true,true);c.expense("Gaz payé hors caisse",100,false,true);c.expense("Règlement fournisseur depuis caisse",200,true,false);
 c.settle(c.purchases()[0].id,200);assert(c.stockQty("S02")==15000);
 auto now=c.bilan(c.localDate(),c.localDate());assert(now.sales==450&&now.expenses==250&&now.costCents==71000&&now.purchases==2960);assert(c.cashSession().expected()==2100);
 auto close=c.closeCash(2090);assert(close.id==id&&close.actual-close.expected()==-10&&c.cashSession().id==0&&c.closedCash().size()==1);
 c.startCash(300);auto n=c.open();c.changeQty(n,"M001","",1);c.pay(n,350);assert(c.cashSession().sales==350&&c.count()==2&&c.closedCash()[0].sales==450);
 c.adjustment("S06",1000,"entree","stock initial");c.adjustment("S06",-500,"sortie","usage");assert(c.bilan(c.localDate(),c.localDate()).unknown==1);
 // Simulate receipt date on previous day without closing the session.
 sqlite3* d=nullptr;assert(sqlite3_open(p,&d)==SQLITE_OK);assert(sqlite3_exec(d,"UPDATE receipts SET time=datetime('now','localtime','-1 day') WHERE order_id=(SELECT order_id FROM ticket_numbers WHERE number=1)",nullptr,nullptr,nullptr)==SQLITE_OK);sqlite3_close(d);
 assert(c.bilan(c.localDate(),c.localDate()).sales==350&&c.closedCash()[0].sales==450);
 std::cout<<"PASS bidons 4 x 5 L, coût FIFO, dépenses caisse/hors caisse, règlement sans double coût, clôture, écart -10 DA, bilans par date indépendants.\n";
}
