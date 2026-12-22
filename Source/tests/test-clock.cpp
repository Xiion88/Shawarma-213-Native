#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){const char*p="tests/isolated-clock.db";std::remove(p);Caisse c(p);c.seed(catalogue("assets/produits.csv"));assert(c.clockProblem().empty());auto o=c.open();c.changeQty(o,"M001","",1);c.pay(o,350);assert(c.count()==1);
sqlite3* raw=nullptr;assert(sqlite3_open(p,&raw)==SQLITE_OK);assert(sqlite3_exec(raw,"UPDATE clock_state SET last_utc=last_utc+86400,last_date=date(last_date,'+1 day')",nullptr,nullptr,nullptr)==SQLITE_OK);assert(!c.clockProblem().empty());auto x=c.open();c.changeQty(x,"M001","",1);try{c.pay(x,350);assert(false);}catch(const std::runtime_error&){}assert(c.count()==1&&c.total(x)==350);
try{c.expense("test",100,true,true);assert(false);}catch(const std::runtime_error&){}assert(c.expenses().empty());
assert(sqlite3_exec(raw,"UPDATE clock_state SET last_utc=CAST(strftime('%s','now') AS INTEGER),last_date=date('now','localtime')",nullptr,nullptr,nullptr)==SQLITE_OK);sqlite3_close(raw);assert(c.clockProblem().empty());c.pay(x,350);assert(c.count()==2);
std::cout<<"PASS recul simulé de date/heure, vente et dépense refusées sans perte du ticket, reprise après correction.\n";}
