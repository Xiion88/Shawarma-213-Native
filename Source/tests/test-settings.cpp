#include "../src/caisse.hpp"
#include <cassert>
#include <cstdio>
#include <iostream>
using namespace pos;
int main(){const char* f="tests/isolated-settings.db";std::remove(f);std::string o;{
Caisse c(f);c.seed(catalogue("assets/produits.csv"));assert(c.setting("night",0)==0&&c.setting("theme_icon",1)==1);o=c.open();c.changeQty(o,"M001","",1);c.changeQty(o,"M001","",1);c.setSetting("night",1);c.setSetting("theme_icon",0);c.setSetting("fullscreen",1);c.setSetting("sleep",1);c.setSetting("sleep_minutes",15);assert(c.total(o)==700);try{c.setSetting("sleep_minutes",0);assert(false);}catch(const std::runtime_error&){}assert(c.count()==0);}
{Caisse c(f);assert(c.setting("night",0)==1&&c.setting("theme_icon",1)==0&&c.setting("fullscreen",0)==1&&c.setting("sleep",0)==1&&c.setting("sleep_minutes",5)==15);assert(c.open()==o&&c.total(o)==700);c.pay(o,1000);assert(c.journal()[0].change==300);c.setSetting("night",0);assert(c.count()==1);}
std::cout<<"PASS réglages persistants, validation durée veille, conservation ticket ouvert, retour clair, vente 700 DA / monnaie 300 DA.\n";}
