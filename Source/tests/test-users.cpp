#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){const char*p="tests/isolated-users.db";std::remove(p);std::string receipt;
{Caisse c(p);c.seed(catalogue("assets/produits.csv"));assert(c.needsSetup());try{c.login("admin","badpass123");assert(false);}catch(const std::runtime_error&){}
c.setupAdmin("admin","Test_Admin_123");assert(!c.needsSetup());try{c.setupAdmin("intrus","Password123");assert(false);}catch(const std::runtime_error&){}try{c.open();assert(false);}catch(const std::runtime_error&){}
c.login("admin","Test_Admin_123");assert(c.isAdmin());c.createVendor("vendeur1","Test_Vendeur_123");c.createVendor("vendeur2","Test_Vendeur_123");
c.logout();try{c.login("vendeur1","badpass123");assert(false);}catch(const std::runtime_error&){}c.login("vendeur1","Test_Vendeur_123");assert(!c.isAdmin()&&c.userName()=="vendeur1");
auto o=c.open();c.changeQty(o,"M001","",1);c.hold(o);c.resume(o);c.pay(o,500);receipt=o;assert(c.receiptActor(o)=="vendeur1"&&c.count()==1);
try{c.purchase("X","0","X1",{{"M020",1,6,500}},0);assert(false);}catch(const std::runtime_error&){}try{c.expense("X",20,true,true);assert(false);}catch(const std::runtime_error&){}try{c.createVendor("intrus","SomePass123");assert(false);}catch(const std::runtime_error&){}try{c.closeCash(0);assert(false);}catch(const std::runtime_error&){}
c.logout();c.login("admin","Test_Admin_123");c.setVendorEnabled("vendeur1",false);c.resetVendorPassword("vendeur2","OtherPass123");c.logout();try{c.login("vendeur1","Test_Vendeur_123");assert(false);}catch(const std::runtime_error&){}
c.login("vendeur2","OtherPass123");assert(c.authenticated());c.logout();}
{Caisse c(p);assert(!c.needsSetup());c.login("admin","Test_Admin_123");assert(c.receiptActor(receipt)=="vendeur1"&&c.accounts().size()==3);}
sqlite3* d=nullptr;assert(sqlite3_open(p,&d)==SQLITE_OK);{Stmt s(d,"SELECT salt,digest,iterations FROM accounts WHERE name='admin'");assert(s.row()&&s.str(0).size()==32&&s.str(1).size()==64&&s.num(2)==600000&&s.str(1)!="Test_Admin_123");}sqlite3_close(d);
std::cout<<"PASS création admin, PBKDF2/sel, mots de passe distincts, login erroné, vendeur sans privilèges, vente attribuée, désactivation, réinitialisation et persistance.\n";}
