#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){auto p="tests/isolated-pagination.db";std::remove(p);Caisse c(p);c.seed(catalogue("assets/produits.csv"));
for(int i=0;i<30;i++){auto o=c.open();c.changeQty(o,"M001","",1);c.pay(o,350);}
auto a=c.journalPage(0,9),b=c.journalPage(8,9),d=c.journalPage(24,9);assert(a.size()==9&&a[0].number==30&&a[8].number==22);assert(b[0].number==22&&b[8].number==14);assert(d.size()==6&&d.back().number==1);auto one=c.receiptById(d.back().id);assert(one.size()==1&&one[0].number==1&&one[0].total==350);assert(c.journalPage(32,9).empty()&&c.count()==30);std::cout<<"PASS journal paginé, détail direct, 30 tickets conservés et numéros stables.\n";}
