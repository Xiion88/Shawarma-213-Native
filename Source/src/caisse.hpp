#pragma once
#include "sqlite_api.h"
#include "password.hpp"
#include <string>
#include <vector>
#include <stdexcept>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <algorithm>
namespace pos {
using Money = long long;
struct Account{std::string name,role;bool enabled;};
struct Product { std::string id,name,cat,image; Money price; bool active=true; };
struct Component {std::string kind,item;Money qty;};
struct Line { std::string id,name,variant; Money qty,price; };
struct Receipt { std::string id; Money total,received,change; std::string time,service; Money number=0; };
struct Stock {std::string id,name,unit; Money qty;};
struct PurchaseLine {std::string item; Money packs,size,price;};
inline bool measured(const std::string& unit){return unit=="g"||unit=="ml";}
inline std::string displayUnit(const std::string& unit){return unit=="g"?"kg":unit=="ml"?"L":unit;}
inline std::string showQty(Money q,const std::string& unit){
 if(!measured(unit))return std::to_string(q);
 std::string sign=q<0?"-":""; if(q<0)q=-q;
 std::string out=sign+std::to_string(q/1000);
 if(q%1000){std::string f=std::to_string(1000+q%1000).substr(1);while(f.back()=='0')f.pop_back();out+=","+f;}return out;
}
inline Money readQty(std::string v,const std::string& unit){
 if(v.empty())throw std::runtime_error("Entrez une quantité");
 Money whole=0,frac=0;int digits=0;bool sep=false,any=false;
 for(char c:v){if((c=='.'||c==',')&&!sep&&measured(unit)){sep=true;continue;}if(c<'0'||c>'9')throw std::runtime_error("Quantité invalide");any=true;if(!sep){whole=whole*10+c-'0';if(whole>1000000)throw std::runtime_error("Quantité trop grande");}else{if(++digits>3)throw std::runtime_error("3 décimales maximum");frac=frac*10+c-'0';}}
 if(!any)throw std::runtime_error("Quantité invalide");
 if(!measured(unit))return whole;
 while(digits++<3)frac*=10;return whole*1000+frac;
}
inline PurchaseLine directPurchase(const Stock& item,Money qty,Money unitPrice){
 if(qty<=0||qty>1000000||unitPrice<0||unitPrice>10000000)throw std::runtime_error("Quantité ou prix invalide");
 if(measured(item.unit)){Money total=(qty*unitPrice+500)/1000;if(total>10000000)throw std::runtime_error("Montant trop élevé");return {item.id,1,qty,total};}
 return {item.id,qty,1,unitPrice};
}
struct CashSession{Money id=0,opening=0,sales=0,out=0,actual=0;std::string begin,end;Money expected()const{return opening+sales-out;}};
struct Expense{std::string time,reason;Money amount;bool cash,charge;};
struct Bilan{Money sales=0,expenses=0,costCents=0,purchases=0,unknown=0,tickets=0;};
struct Movement {std::string time,kind,ref;Money qty;};
struct Purchase {std::string id,supplier,phone,number,time;Money total,paid;};
struct Stmt{
 sqlite3* db;sqlite3_stmt* p=nullptr;
 Stmt(sqlite3* d,const char* sql):db(d){if(sqlite3_prepare_v2(db,sql,-1,&p,nullptr)!=SQLITE_OK)throw std::runtime_error(sqlite3_errmsg(db));}
 ~Stmt(){sqlite3_finalize(p);} Stmt(const Stmt&)=delete;Stmt& operator=(const Stmt&)=delete;
 void t(int i,const std::string& v){if(sqlite3_bind_text(p,i,v.c_str(),-1,SQLITE_TRANSIENT)!=SQLITE_OK)throw std::runtime_error(sqlite3_errmsg(db));}
 void n(int i,Money v){if(sqlite3_bind_int64(p,i,v)!=SQLITE_OK)throw std::runtime_error(sqlite3_errmsg(db));}
 bool row(){int r=sqlite3_step(p);if(r==SQLITE_ROW)return true;if(r==SQLITE_DONE)return false;throw std::runtime_error(sqlite3_errmsg(db));}
 void done(){if(row())throw std::runtime_error("Resultat inattendu");}
 std::string str(int i){auto v=sqlite3_column_text(p,i);return v?(const char*)v:"";}
 Money num(int i){return sqlite3_column_int64(p,i);}
};
class Caisse {
 sqlite3* db=nullptr;std::string actor,role;bool localMode=false;
 void exec(const char* sql){char* msg=nullptr;if(sqlite3_exec(db,sql,nullptr,nullptr,&msg)!=SQLITE_OK){std::string e=msg?msg:sqlite3_errmsg(db);sqlite3_free(msg);throw std::runtime_error(e);}}
 std::string scalar(const char* sql){Stmt s(db,sql);return s.row()?s.str(0):"";}
 struct Tx{Caisse& c;bool ok=false;Tx(Caisse& a):c(a){c.exec("BEGIN IMMEDIATE");}void commit(){c.exec("COMMIT");ok=true;}~Tx(){if(!ok){try{c.exec("ROLLBACK");}catch(...){}}}};
 std::string status(const std::string& id){Stmt s(db,"SELECT status FROM orders WHERE id=?");s.t(1,id);return s.row()?s.str(0):"";}
 void ensureActive(const std::string& id){if(status(id)!="active")throw std::runtime_error("Commande non active");}
 Money lastRow(){Stmt s(db,"SELECT last_insert_rowid()");s.row();return s.num(0);}
 Money openId(){Stmt s(db,"SELECT COALESCE(MAX(id),0) FROM cash_sessions WHERE end IS NULL");s.row();return s.num(0);}
 Money ensureSession(){auto id=openId();if(id)return id;exec("INSERT INTO cash_sessions(opening) VALUES(0)");return lastRow();}
 void addLot(const std::string& item,Money qty,Money cents,bool known){
  auto after=stockQty(item);auto available=std::min(qty,std::max<Money>(0,after));if(available<=0)return;
  // avoid overflow; quantities and values bounded, split in integer arithmetic.
  Money value=(cents/qty)*available+(cents%qty)*available/qty;
  Stmt l(db,"INSERT INTO lots(item,qty,cents,known) VALUES(?,?,?,?)");l.t(1,item);l.n(2,available);l.n(3,value);l.n(4,known);l.done();
 }
 void costOut(const std::string& item,Money qty,Money movement){
  Stmt q(db,"SELECT id,qty,cents,known FROM lots WHERE item=? AND qty>0 ORDER BY id");q.t(1,item);Money cost=0,unknown=0,remaining=qty;
  struct Lot{Money id,qty,cents,known;};std::vector<Lot> lots;while(q.row())lots.push_back({q.num(0),q.num(1),q.num(2),q.num(3)});
  for(auto& l:lots){if(remaining<=0)break;auto take=std::min(remaining,l.qty);Money c=(l.cents/l.qty)*take+(l.cents%l.qty)*take/l.qty;if(l.known)cost+=c;else unknown+=take;Stmt u(db,"UPDATE lots SET qty=qty-?,cents=cents-? WHERE id=?");u.n(1,take);u.n(2,c);u.n(3,l.id);u.done();remaining-=take;}
  unknown+=remaining;Stmt m(db,"INSERT INTO consumption(movement,cost_cents,unknown_qty) VALUES(?,?,?)");m.n(1,movement);m.n(2,cost);m.n(3,unknown);m.done();
 }
 void checkClock(){
 auto error=clockProblem();if(!error.empty())throw std::runtime_error(error);
 exec("INSERT OR IGNORE INTO clock_state(id,last_utc,last_date) VALUES(1,CAST(strftime('%s','now') AS INTEGER),date('now','localtime')); UPDATE clock_state SET last_utc=MAX(last_utc,CAST(strftime('%s','now') AS INTEGER)),last_date=MAX(last_date,date('now','localtime')) WHERE id=1;");
 }
 bool hasAccounts(){Stmt s(db,"SELECT COUNT(*) FROM accounts");s.row();return s.num(0)>0;}
 void authRequired(){if(hasAccounts()&&actor.empty())throw std::runtime_error("Connexion requise");}
 void adminRequired(){if((hasAccounts()||localMode)&&role!="admin")throw std::runtime_error("Accès administrateur requis");}
 void audit(const std::string& event,const std::string& ref){Stmt s(db,"INSERT INTO audit(actor,event,ref) VALUES(?,?,?)");s.t(1,actor.empty()?"Système":actor);s.t(2,event);s.t(3,ref);s.done();}
 void addAccount(const std::string& name,const std::string& password,const std::string& newRole){if(name.size()<2||name.size()>60||name.find_first_of("\r\n\t")!=std::string::npos||password.size()<8||password.size()>160)throw std::runtime_error("Identifiant et mot de passe (8 caractères minimum) requis");auto sl=salt();auto hash=digest(password,sl);Stmt s(db,"INSERT INTO accounts(name,role,salt,digest,iterations) VALUES(?,?,?,?,?)");s.t(1,name);s.t(2,newRole);s.t(3,sl);s.t(4,hash);s.n(5,rounds);s.done();}
 std::vector<Component> getComponents(const std::string& pid){Stmt s(db,"SELECT kind,item,qty FROM components WHERE product=? ORDER BY kind,item");s.t(1,pid);std::vector<Component> v;while(s.row())v.push_back({s.str(0),s.str(1),s.num(2)});return v;}
 void consume(const std::string& receipt,const std::string& parent,const std::string& pid,Money qty,int depth=0){
 auto parts=getComponents(pid);
 if(parts.empty()&&(pid=="M020"||pid=="M021"))parts.push_back({"stock",pid,1});
 for(auto& c:parts){if(qty>1000000000/c.qty)throw std::runtime_error("Quantité trop grande");auto n=qty*c.qty;
 if(c.kind=="product"){if(depth>=1)throw std::runtime_error("Pack imbriqué interdit");Stmt q(db,"SELECT name FROM products WHERE id=?");q.t(1,c.item);if(!q.row())throw std::runtime_error("Composant absent");Stmt z(db,"INSERT INTO sold_components VALUES(?,?,?,?,?,?)");z.t(1,receipt);z.t(2,parent);z.t(3,c.kind);z.t(4,c.item);z.n(5,n);z.t(6,q.str(0));z.done();consume(receipt,parent,c.item,n,depth+1);}
 else{Stmt q(db,"SELECT name FROM stock WHERE id=?");q.t(1,c.item);if(!q.row())throw std::runtime_error("Matière absente");Stmt z(db,"INSERT INTO sold_components VALUES(?,?,?,?,?,?)");z.t(1,receipt);z.t(2,parent);z.t(3,c.kind);z.t(4,c.item);z.n(5,n);z.t(6,q.str(0));z.done();Stmt m(db,"INSERT INTO stock_mov(item,qty,kind,ref) VALUES(?,?,'vente',?)");m.t(1,c.item);m.n(2,-n);m.t(3,receipt);m.done();costOut(c.item,n,lastRow());}}
 }
 void copyDb(sqlite3* dst,sqlite3* src){sqlite3_backup* b=sqlite3_backup_init(dst,"main",src,"main");if(!b)throw std::runtime_error(sqlite3_errmsg(dst));int r=sqlite3_backup_step(b,-1);int f=sqlite3_backup_finish(b);if(r!=SQLITE_DONE||f!=SQLITE_OK)throw std::runtime_error("Sauvegarde ou restauration impossible");}
public:
 explicit Caisse(const std::string& path){if(sqlite3_open(path.c_str(),&db)!=SQLITE_OK){std::string e=sqlite3_errmsg(db);sqlite3_close(db);throw std::runtime_error(e);}try{
 sqlite3_busy_timeout(db,5000);{Stmt q(db,"PRAGMA application_id");if(q.row()&&q.num(0)!=0&&q.num(0)!=1397248308)throw std::runtime_error("Base de test incompatible avec la production");}
 exec("PRAGMA foreign_keys=ON; PRAGMA journal_mode=DELETE; PRAGMA synchronous=FULL; PRAGMA application_id=1397248308; PRAGMA user_version=12;");
 exec("CREATE TABLE IF NOT EXISTS products(id TEXT PRIMARY KEY,name TEXT NOT NULL,cat TEXT NOT NULL,price INTEGER NOT NULL CHECK(price>=0),image TEXT NOT NULL,active INTEGER DEFAULT 1);"
 "CREATE TABLE IF NOT EXISTS orders(id TEXT PRIMARY KEY,status TEXT NOT NULL CHECK(status IN ('active','pending','paid','void')),service TEXT NOT NULL DEFAULT 'Sur place',created TEXT NOT NULL DEFAULT (datetime('now','localtime')));"
 "CREATE UNIQUE INDEX IF NOT EXISTS one_active ON orders(status) WHERE status='active';"
 "CREATE TABLE IF NOT EXISTS lines(order_id TEXT REFERENCES orders(id),product_id TEXT,name TEXT NOT NULL,variant TEXT NOT NULL DEFAULT '',qty INTEGER NOT NULL CHECK(qty BETWEEN 1 AND 999),price INTEGER NOT NULL CHECK(price>=0),PRIMARY KEY(order_id,product_id,variant));"
 "CREATE TABLE IF NOT EXISTS receipts(order_id TEXT PRIMARY KEY REFERENCES orders(id),time TEXT NOT NULL DEFAULT (datetime('now','localtime')),total INTEGER NOT NULL,received INTEGER NOT NULL,change_due INTEGER NOT NULL CHECK(change_due>=0));"
 "CREATE INDEX IF NOT EXISTS receipt_date ON receipts(time); CREATE TABLE IF NOT EXISTS ticket_numbers(number INTEGER PRIMARY KEY AUTOINCREMENT,order_id TEXT NOT NULL UNIQUE REFERENCES receipts(order_id)); INSERT INTO ticket_numbers(order_id) SELECT r.order_id FROM receipts r WHERE NOT EXISTS(SELECT 1 FROM ticket_numbers n WHERE n.order_id=r.order_id) ORDER BY r.rowid;"
 "CREATE TABLE IF NOT EXISTS cash_sessions(id INTEGER PRIMARY KEY,begin TEXT DEFAULT(datetime('now','localtime')),end TEXT,opening INTEGER NOT NULL,actual INTEGER);"
 "CREATE UNIQUE INDEX IF NOT EXISTS open_cash ON cash_sessions((1)) WHERE end IS NULL;"
 "CREATE TABLE IF NOT EXISTS cash_sales(receipt TEXT PRIMARY KEY REFERENCES receipts(order_id),session INTEGER REFERENCES cash_sessions(id));"
 "CREATE TABLE IF NOT EXISTS expenses(id INTEGER PRIMARY KEY,time TEXT DEFAULT(datetime('now','localtime')),reason TEXT NOT NULL,amount INTEGER NOT NULL CHECK(amount>0),cash INTEGER NOT NULL,charge INTEGER NOT NULL,session INTEGER REFERENCES cash_sessions(id));"
 "CREATE TABLE IF NOT EXISTS lots(id INTEGER PRIMARY KEY,item TEXT REFERENCES stock(id),qty INTEGER NOT NULL,cents INTEGER NOT NULL,known INTEGER NOT NULL);"
 "CREATE TABLE IF NOT EXISTS consumption(movement INTEGER PRIMARY KEY REFERENCES stock_mov(id),cost_cents INTEGER NOT NULL,unknown_qty INTEGER NOT NULL,time TEXT DEFAULT(datetime('now','localtime')));"
 "CREATE TABLE IF NOT EXISTS product_photos(product TEXT PRIMARY KEY REFERENCES products(id),image_hex TEXT NOT NULL);"
 "CREATE TABLE IF NOT EXISTS components(product TEXT REFERENCES products(id),kind TEXT CHECK(kind IN ('stock','product')),item TEXT,qty INTEGER NOT NULL CHECK(qty>0),PRIMARY KEY(product,kind,item));"
 "CREATE TABLE IF NOT EXISTS sold_components(receipt TEXT REFERENCES receipts(order_id),product TEXT,kind TEXT,item TEXT,qty INTEGER NOT NULL,name TEXT);"
 "CREATE TABLE IF NOT EXISTS app_config(key TEXT PRIMARY KEY,value TEXT NOT NULL);"
 "CREATE TABLE IF NOT EXISTS accounts(name TEXT PRIMARY KEY COLLATE NOCASE,role TEXT NOT NULL CHECK(role IN ('admin','vendeur')),salt TEXT NOT NULL,digest TEXT NOT NULL,iterations INTEGER NOT NULL,enabled INTEGER DEFAULT 1);"
 "CREATE TABLE IF NOT EXISTS audit(id INTEGER PRIMARY KEY,time TEXT DEFAULT(datetime('now','localtime')),actor TEXT NOT NULL,event TEXT NOT NULL,ref TEXT NOT NULL);"
 "CREATE TABLE IF NOT EXISTS receipt_actor(receipt TEXT PRIMARY KEY REFERENCES receipts(order_id),actor TEXT NOT NULL);"
 "CREATE TABLE IF NOT EXISTS clock_state(id INTEGER PRIMARY KEY CHECK(id=1),last_utc INTEGER NOT NULL,last_date TEXT NOT NULL);"
 "CREATE TABLE IF NOT EXISTS settings(key TEXT PRIMARY KEY,value INTEGER NOT NULL);"
 "CREATE TABLE IF NOT EXISTS stock(id TEXT PRIMARY KEY,name TEXT NOT NULL,unit TEXT NOT NULL);"
 "CREATE TABLE IF NOT EXISTS suppliers(id TEXT PRIMARY KEY,name TEXT NOT NULL,phone TEXT NOT NULL,UNIQUE(name,phone));"
 "CREATE TABLE IF NOT EXISTS purchases(id TEXT PRIMARY KEY,supplier_id TEXT NOT NULL REFERENCES suppliers(id),number TEXT NOT NULL,time TEXT NOT NULL DEFAULT(datetime('now','localtime')),total INTEGER NOT NULL,paid INTEGER NOT NULL CHECK(paid>=0 AND paid<=total),UNIQUE(supplier_id,number));"
 "CREATE TABLE IF NOT EXISTS purchase_lines(purchase_id TEXT REFERENCES purchases(id),item TEXT REFERENCES stock(id),packs INTEGER NOT NULL CHECK(packs>0),size INTEGER NOT NULL CHECK(size>0),price INTEGER NOT NULL CHECK(price>=0));"
 "CREATE TABLE IF NOT EXISTS stock_mov(id INTEGER PRIMARY KEY,item TEXT REFERENCES stock(id),qty INTEGER NOT NULL,kind TEXT NOT NULL,ref TEXT NOT NULL,time TEXT DEFAULT(datetime('now','localtime')));"
 "CREATE INDEX IF NOT EXISTS stock_item ON stock_mov(item);"
 "CREATE TABLE IF NOT EXISTS supplier_payments(id INTEGER PRIMARY KEY,purchase_id TEXT REFERENCES purchases(id),amount INTEGER CHECK(amount>0),time TEXT DEFAULT(datetime('now','localtime')));");
 exec("INSERT OR IGNORE INTO stock VALUES ('S01','Poulet','g'),('S02','Huile','ml'),('S03','Yaourt nature','g'),('S04','Mayonnaise','g'),('S05','Oeufs','unité'),('S06','Tomates','g'),('S07','Salade','g'),('S08','Pommes de terre','g'),('S09','Riz','g'),('S10','Sauces','g'),('S11','Papier emballage','unité'),('S12','Sachets','unité'),('S13','Pots à sauce','unité'),('S14','Boîtes poutine','unité'),('S15','Serviettes','unité'),('S16','Boîtes à emporter','unité'),('S17','Harissa','g'),('M020','Canettes','unité'),('M021','Boissons 1 L','unité');");
 }catch(...){sqlite3_close(db);throw;}}
 ~Caisse(){sqlite3_close(db);}
 Caisse(const Caisse&)=delete;
 void openVendorSession(){localMode=true;role="vendeur";actor=config("vendor_name");if(actor.empty())actor="Vendeur local";audit("mode vendeur sans mot de passe",role);}
 std::string adminName(){Stmt s(db,"SELECT name FROM accounts WHERE role='admin' AND enabled=1 ORDER BY name LIMIT 1");return s.row()?s.str(0):"admin";}
 bool needsSetup(){return !hasAccounts();}
 bool authenticated()const{return !actor.empty();}
 bool isAdmin()const{return role=="admin";}
 std::string userName()const{return actor;}
 std::string userRole()const{return role;}
 void setupAdmin(const std::string& name,const std::string& pw){Tx tx(*this);if(hasAccounts())throw std::runtime_error("Administrateur déjà créé");addAccount(name,pw,"admin");tx.commit();}
 void login(const std::string& name,const std::string& pw){localMode=false;actor.clear();role.clear();if(pw.size()>160||name.size()>60)throw std::runtime_error("Identifiant ou mot de passe incorrect");Stmt s(db,"SELECT name,role,salt,digest,iterations,enabled FROM accounts WHERE name=?");s.t(1,name);bool found=s.row();std::string st=found?s.str(2):"00112233445566778899aabbccddeeff";auto h=digest(pw,st,found?(int)s.num(4):rounds);if(!found||!constantSame(h,s.str(3))||!s.num(5))throw std::runtime_error("Identifiant ou mot de passe incorrect");actor=s.str(0);role=s.str(1);audit("connexion",actor);}
 void changeOwnAdminPassword(const std::string& pw){adminRequired();if(!isAdmin()||actor.empty()||pw.size()<8||pw.size()>160)throw std::runtime_error("Mot de passe 8 caractères minimum");auto sl=salt(),hash=digest(pw,sl);Tx tx(*this);Stmt s(db,"UPDATE accounts SET salt=?,digest=?,iterations=? WHERE name=? AND role='admin' AND enabled=1");s.t(1,sl);s.t(2,hash);s.n(3,rounds);s.t(4,actor);s.done();if(scalar("SELECT changes()")!="1")throw std::runtime_error("Compte administrateur introuvable");audit("mot de passe admin modifié",actor);tx.commit();}
 void setVendorName(const std::string& name){adminRequired();if(!isAdmin()||name.empty()||name.size()>60||name.find_first_of("\r\n\t")!=std::string::npos)throw std::runtime_error("Nom du vendeur invalide (60 caractères maximum)");setConfig("vendor_name",name);audit("nom vendeur modifié",name);}
 void logout(){if(!actor.empty())audit("deconnexion",actor);actor.clear();role.clear();}
 std::vector<Account> accounts(){adminRequired();Stmt s(db,"SELECT name,role,enabled FROM accounts ORDER BY role,name");std::vector<Account> v;while(s.row())v.push_back({s.str(0),s.str(1),s.num(2)!=0});return v;}
 void createVendor(const std::string& name,const std::string& pw){adminRequired();if(!hasAccounts())throw std::runtime_error("Créer l’administrateur d’abord");Tx tx(*this);addAccount(name,pw,"vendeur");audit("creation vendeur",name);tx.commit();}
 void setVendorEnabled(const std::string& name,bool enabled){adminRequired();Tx tx(*this);Stmt q(db,"SELECT role FROM accounts WHERE name=?");q.t(1,name);if(!q.row()||q.str(0)!="vendeur")throw std::runtime_error("Compte vendeur requis");Stmt s(db,"UPDATE accounts SET enabled=? WHERE name=?");s.n(1,enabled);s.t(2,name);s.done();audit(enabled?"activation vendeur":"desactivation vendeur",name);tx.commit();}
 void resetVendorPassword(const std::string& name,const std::string& pw){adminRequired();if(pw.size()<8||pw.size()>160)throw std::runtime_error("Mot de passe 8 caractères minimum");Tx tx(*this);Stmt q(db,"SELECT role FROM accounts WHERE name=?");q.t(1,name);if(!q.row()||q.str(0)!="vendeur")throw std::runtime_error("Compte vendeur requis");auto sl=salt(),hash=digest(pw,sl);Stmt s(db,"UPDATE accounts SET salt=?,digest=?,iterations=? WHERE name=?");s.t(1,sl);s.t(2,hash);s.n(3,rounds);s.t(4,name);s.done();audit("reinitialisation vendeur",name);tx.commit();}
 std::string receiptActor(const std::string& id){Stmt s(db,"SELECT actor FROM receipt_actor WHERE receipt=?");s.t(1,id);return s.row()?s.str(0):"Système";}
 std::string clockProblem(){Stmt s(db,"SELECT date('now','localtime'),CAST(strftime('%s','now') AS INTEGER),COALESCE((SELECT last_utc FROM clock_state WHERE id=1),0),COALESCE((SELECT last_date FROM clock_state WHERE id=1),'')");s.row();auto now=s.str(0);if(now<"2026-12-01"||now<s.str(3)||s.num(1)+300<s.num(2))return "Date/heure Windows incorrecte. Corrigez l'horloge avant de continuer.";return "";}
 Money setting(const std::string& key,Money fallback){Stmt s(db,"SELECT value FROM settings WHERE key=?");s.t(1,key);return s.row()?s.num(0):fallback;}
 void setSetting(const std::string& key,Money v){adminRequired();if(key=="night"||key=="theme_icon"||key=="fullscreen"||key=="sleep"){if(v!=0&&v!=1)throw std::runtime_error("Réglage invalide");}else if(key=="sleep_minutes"){if(v<1||v>120)throw std::runtime_error("Durée invalide");}else throw std::runtime_error("Réglage inconnu");Tx tx(*this);Stmt s(db,"INSERT OR REPLACE INTO settings(key,value) VALUES(?,?)");s.t(1,key);s.n(2,v);s.done();tx.commit();}
 void seed(const std::vector<Product>& ps){Tx tx(*this);for(auto& p:ps){Stmt s(db,"INSERT OR IGNORE INTO products(id,name,cat,price,image) VALUES(?,?,?,?,?)");s.t(1,p.id);s.t(2,p.name);s.t(3,p.cat);s.n(4,p.price);s.t(5,p.image);s.done();}tx.commit();}
 std::vector<Product> products(){Stmt s(db,"SELECT id,name,cat,image,price FROM products WHERE active=1 ORDER BY id");std::vector<Product> ps;while(s.row())ps.push_back({s.str(0),s.str(1),s.str(2),s.str(3),s.num(4)});return ps;}
 std::vector<Product> allProducts(){adminRequired();Stmt s(db,"SELECT id,name,cat,image,price,active FROM products ORDER BY id");std::vector<Product> v;while(s.row())v.push_back({s.str(0),s.str(1),s.str(2),s.str(3),s.num(4),s.num(5)!=0});return v;}
 std::string saveProduct(const std::string& id,const std::string& name,const std::string& cat,Money price,bool active,const std::string& photo=""){
  adminRequired();static const std::vector<std::string> cats={"Sandwichs & Tacos","Poutines","Box & Plats","Suppléments & Boissons","Promotions"};if(name.empty()||name.size()>100||price<=0||price>10000000||std::find(cats.begin(),cats.end(),cat)==cats.end()||photo.size()>400000)throw std::runtime_error("Nom, catégorie ou prix invalide");
  Tx tx(*this);auto p=id.empty()?"P"+scalar("SELECT lower(hex(randomblob(8)))"):id;if(id.empty()){Stmt s(db,"INSERT INTO products(id,name,cat,price,image,active) VALUES(?,?,?,?,?,?)");s.t(1,p);s.t(2,name);s.t(3,cat);s.n(4,price);s.t(5,"");s.n(6,active);s.done();}else{Stmt q(db,"SELECT cat FROM products WHERE id=?");q.t(1,id);if(!q.row())throw std::runtime_error("Produit absent");if(cat!="Promotions"&&q.str(0)=="Promotions"){auto v=getComponents(id);for(auto& c:v)if(c.kind=="product")throw std::runtime_error("Retirer les composants du pack avant changement de catégorie");}if(cat=="Promotions"){Stmt r(db,"SELECT COUNT(*) FROM components WHERE kind='product' AND item=?");r.t(1,id);r.row();if(r.num(0)>0)throw std::runtime_error("Produit utilisé dans un pack");}Stmt s(db,"UPDATE products SET name=?,cat=?,price=?,active=? WHERE id=?");s.t(1,name);s.t(2,cat);s.n(3,price);s.n(4,active);s.t(5,id);s.done();}
  if(!photo.empty()){auto raw=unhex(photo);if(raw.size()<4||raw[0]!=0xff||raw[1]!=0xd8)throw std::runtime_error("Photo JPEG invalide");Stmt s(db,"INSERT OR REPLACE INTO product_photos VALUES(?,?)");s.t(1,p);s.t(2,photo);s.done();}audit("produit",p);tx.commit();return p;}
 std::string photo(const std::string& id){Stmt s(db,"SELECT image_hex FROM product_photos WHERE product=?");s.t(1,id);return s.row()?s.str(0):"";}
 std::vector<Component> components(const std::string& id){adminRequired();return getComponents(id);}
 void setComponent(const std::string& pid,const std::string& kind,const std::string& item,Money qty){adminRequired();if(qty<0||qty>1000000||(kind!="stock"&&kind!="product")||pid==item&&kind=="product")throw std::runtime_error("Composant invalide");Tx tx(*this);
 Stmt q(db,"SELECT cat FROM products WHERE id=?");q.t(1,pid);if(!q.row())throw std::runtime_error("Produit absent");if(kind=="product"){if(q.str(0)!="Promotions")throw std::runtime_error("Produit dans un Pack uniquement");Stmt r(db,"SELECT cat FROM products WHERE id=?");r.t(1,item);if(!r.row()||r.str(0)=="Promotions")throw std::runtime_error("Pack imbriqué interdit");}else{Stmt r(db,"SELECT id FROM stock WHERE id=?");r.t(1,item);if(!r.row())throw std::runtime_error("Matière absente");}
 if(qty==0){Stmt d(db,"DELETE FROM components WHERE product=? AND kind=? AND item=?");d.t(1,pid);d.t(2,kind);d.t(3,item);d.done();}else{Stmt r(db,"INSERT OR REPLACE INTO components VALUES(?,?,?,?)");r.t(1,pid);r.t(2,kind);r.t(3,item);r.n(4,qty);r.done();}audit("recette ou pack",pid);tx.commit();}
 std::string config(const std::string& key){Stmt s(db,"SELECT value FROM app_config WHERE key=?");s.t(1,key);return s.row()?s.str(0):"";}
 void setConfig(const std::string& key,const std::string& value){adminRequired();if(value.size()>4096)throw std::runtime_error("Valeur trop longue");Tx tx(*this);Stmt s(db,"INSERT OR REPLACE INTO app_config VALUES(?,?)");s.t(1,key);s.t(2,value);s.done();tx.commit();}
 void backup(const std::string& path,bool automatic=false){if(!automatic)adminRequired();sqlite3* dest=nullptr;if(sqlite3_open(path.c_str(),&dest)!=SQLITE_OK){if(dest)sqlite3_close(dest);throw std::runtime_error("Destination indisponible");}try{copyDb(dest,db);sqlite3_close(dest);}catch(...){sqlite3_close(dest);throw;}}
 void restore(const std::string& path,const std::string& safety,bool allowLegacyNoAdmin=false){adminRequired();sqlite3* src=nullptr;if(sqlite3_open_v2(path.c_str(),&src,SQLITE_OPEN_READONLY,nullptr)!=SQLITE_OK){if(src)sqlite3_close(src);throw std::runtime_error("Sauvegarde illisible");}try{{Stmt q(src,"PRAGMA application_id");if(!q.row()||q.num(0)!=1397248308)throw std::runtime_error("Sauvegarde SHAWARMA invalide");}{Stmt q(src,"PRAGMA user_version");if(!q.row()||q.num(0)!=12)throw std::runtime_error("Version incompatible");}{Stmt q(src,"PRAGMA integrity_check");if(!q.row()||q.str(0)!="ok")throw std::runtime_error("Sauvegarde corrompue");}{Stmt q(src,"SELECT COUNT(*) FROM accounts WHERE role='admin' AND enabled=1");if((!q.row()||!q.num(0))&&!allowLegacyNoAdmin)throw std::runtime_error("Sauvegarde sans administrateur");}backup(safety);copyDb(db,src);sqlite3_close(src);actor.clear();role.clear();}catch(...){sqlite3_close(src);throw;}}
 std::string active(){return scalar("SELECT id FROM orders WHERE status='active'");}
 std::string open(){authRequired();Tx tx(*this);auto id=active();if(id.empty()){id=scalar("SELECT lower(hex(randomblob(16)))");Stmt s(db,"INSERT INTO orders(id,status) VALUES(?,'active')");s.t(1,id);s.done();}tx.commit();return id;}
 void service(const std::string& id,const std::string& value){authRequired();if(value!="Sur place"&&value!="A emporter")throw std::runtime_error("Service invalide");Tx tx(*this);ensureActive(id);Stmt s(db,"UPDATE orders SET service=? WHERE id=?");s.t(1,value);s.t(2,id);s.done();tx.commit();}
 std::string service(const std::string& id){Stmt s(db,"SELECT service FROM orders WHERE id=?");s.t(1,id);return s.row()?s.str(0):"Sur place";}
 std::vector<Line> lines(const std::string& id){Stmt s(db,"SELECT product_id,name,variant,qty,price FROM lines WHERE order_id=? ORDER BY rowid");s.t(1,id);std::vector<Line> ls;while(s.row())ls.push_back({s.str(0),s.str(1),s.str(2),s.num(3),s.num(4)});return ls;}
 Money total(const std::string& id){Stmt s(db,"SELECT COALESCE(SUM(qty*price),0) FROM lines WHERE order_id=?");s.t(1,id);if(!s.row())throw std::runtime_error("Total absent");return s.num(0);}
 void changeQty(const std::string& id,const std::string& pid,const std::string& var,int delta){authRequired();
 if(delta!=1&&delta!=-1)throw std::runtime_error("Quantite invalide");Tx tx(*this);ensureActive(id);
 {Stmt q(db,"SELECT qty FROM lines WHERE order_id=? AND product_id=? AND variant=?");q.t(1,id);q.t(2,pid);q.t(3,var);
 if(q.row()){auto qty=q.num(0)+delta;if(qty>999)throw std::runtime_error("Quantite maximale");Stmt u(db,qty<=0?"DELETE FROM lines WHERE order_id=? AND product_id=? AND variant=?":delta==1?"UPDATE lines SET qty=qty+1 WHERE order_id=? AND product_id=? AND variant=?":"UPDATE lines SET qty=qty-1 WHERE order_id=? AND product_id=? AND variant=?");u.t(1,id);u.t(2,pid);u.t(3,var);u.done();tx.commit();return;}}
 if(delta<0){tx.commit();return;}
 Stmt q(db,"SELECT name,price FROM products WHERE id=? AND active=1");q.t(1,pid);if(!q.row())throw std::runtime_error("Produit indisponible");
 Stmt u(db,"INSERT INTO lines(order_id,product_id,name,variant,qty,price) VALUES(?,?,?,?,1,?)");u.t(1,id);u.t(2,pid);u.t(3,q.str(0));u.t(4,var);u.n(5,q.num(1));u.done();tx.commit();}
 void hold(const std::string& id){authRequired();Tx tx(*this);ensureActive(id);if(lines(id).empty())throw std::runtime_error("Commande vide");Stmt s(db,"UPDATE orders SET status='pending' WHERE id=?");s.t(1,id);s.done();tx.commit();}
 std::vector<std::string> pending(){Stmt s(db,"SELECT id FROM orders WHERE status='pending' ORDER BY created,rowid");std::vector<std::string> v;while(s.row())v.push_back(s.str(0));return v;}
 void resume(const std::string& id){authRequired();Tx tx(*this);if(status(id)!="pending")throw std::runtime_error("Commande non en attente");auto a=active();if(!a.empty()){if(!lines(a).empty())throw std::runtime_error("Mettre la commande actuelle en attente");Stmt x(db,"UPDATE orders SET status='void' WHERE id=?");x.t(1,a);x.done();}Stmt s(db,"UPDATE orders SET status='active' WHERE id=?");s.t(1,id);s.done();tx.commit();}
 void cancel(const std::string& id){authRequired();Tx tx(*this);auto st=status(id);if(st!="active"&&st!="pending")throw std::runtime_error("Impossible d'annuler");Stmt s(db,"UPDATE orders SET status='void' WHERE id=?");s.t(1,id);s.done();audit("annulation commande",id);tx.commit();}
 Receipt pay(const std::string& id,Money received){authRequired();Tx tx(*this);
 {Stmt r(db,"SELECT total,received,change_due FROM receipts WHERE order_id=?");r.t(1,id);if(r.row()){Receipt out{id,r.num(0),r.num(1),r.num(2)};tx.commit();return out;}}
 ensureActive(id);checkClock();auto t=total(id);if(lines(id).empty()||t<=0)throw std::runtime_error("Commande vide");if(received<t)throw std::runtime_error("Montant insuffisant");if(received>1000000000)throw std::runtime_error("Montant hors limite");
 Stmt s(db,"INSERT INTO receipts(order_id,total,received,change_due) VALUES(?,?,?,?)");s.t(1,id);s.n(2,t);s.n(3,received);s.n(4,received-t);s.done();
 Stmt u(db,"UPDATE orders SET status='paid' WHERE id=?");u.t(1,id);u.done();
 {Stmt n(db,"INSERT INTO ticket_numbers(order_id) VALUES(?)");n.t(1,id);n.done();}
 {Stmt cs(db,"INSERT INTO cash_sales(receipt,session) VALUES(?,?)");cs.t(1,id);cs.n(2,ensureSession());cs.done();}
 for(const auto& l:lines(id))consume(id,l.id,l.id,l.qty);
 {Stmt ar(db,"INSERT INTO receipt_actor(receipt,actor) VALUES(?,?)");ar.t(1,id);ar.t(2,actor.empty()?"Système":actor);ar.done();}audit("vente",id);tx.commit();return{id,t,received,received-t};}
 Money count(){Stmt s(db,"SELECT COUNT(*) FROM receipts");s.row();return s.num(0);}
 Money sales(){Stmt s(db,"SELECT COALESCE(SUM(total),0) FROM receipts");s.row();return s.num(0);}
 std::vector<Receipt> journal(){Stmt s(db,"SELECT r.order_id,r.total,r.received,r.change_due,r.time,o.service,n.number FROM receipts r JOIN orders o ON o.id=r.order_id JOIN ticket_numbers n ON n.order_id=r.order_id ORDER BY n.number DESC");std::vector<Receipt> v;while(s.row())v.push_back({s.str(0),s.num(1),s.num(2),s.num(3),s.str(4),s.str(5),s.num(6)});return v;}
 std::vector<Receipt> journalPage(int offset,int limit){if(offset<0||limit<=0||limit>100)throw std::runtime_error("Page invalide");Stmt s(db,"SELECT r.order_id,r.total,r.received,r.change_due,r.time,o.service,n.number FROM ticket_numbers n JOIN receipts r ON r.order_id=n.order_id JOIN orders o ON o.id=r.order_id ORDER BY n.number DESC LIMIT ? OFFSET ?");s.n(1,limit);s.n(2,offset);std::vector<Receipt> v;while(s.row())v.push_back({s.str(0),s.num(1),s.num(2),s.num(3),s.str(4),s.str(5),s.num(6)});return v;}
 std::vector<Receipt> receiptById(const std::string& id){Stmt s(db,"SELECT r.order_id,r.total,r.received,r.change_due,r.time,o.service,n.number FROM receipts r JOIN orders o ON o.id=r.order_id JOIN ticket_numbers n ON n.order_id=r.order_id WHERE r.order_id=?");s.t(1,id);std::vector<Receipt> v;while(s.row())v.push_back({s.str(0),s.num(1),s.num(2),s.num(3),s.str(4),s.str(5),s.num(6)});return v;}
 std::vector<Stock> inventory(){Stmt s(db,"SELECT s.id,s.name,s.unit,COALESCE(SUM(m.qty),0) FROM stock s LEFT JOIN stock_mov m ON m.item=s.id GROUP BY s.id ORDER BY s.name");std::vector<Stock> out;while(s.row())out.push_back({s.str(0),s.str(1),s.str(2),s.num(3)});return out;}
 std::vector<Movement> movements(const std::string& id){Stmt s(db,"SELECT time,kind,ref,qty FROM stock_mov WHERE item=? ORDER BY id DESC");s.t(1,id);std::vector<Movement> v;while(s.row())v.push_back({s.str(0),s.str(1),s.str(2),s.num(3)});return v;}
 Money stockQty(const std::string& id){Stmt s(db,"SELECT COALESCE(SUM(qty),0) FROM stock_mov WHERE item=?");s.t(1,id);s.row();return s.num(0);}
 void adjustment(const std::string& id,Money delta,const std::string& kind,const std::string& reason){adminRequired();if(delta==0||reason.empty()||delta>1000000000||delta< -1000000000)throw std::runtime_error("Quantité ou motif invalide");if(kind!="consommation"&&kind!="perte"&&kind!="inventaire"&&kind!="entree"&&kind!="sortie")throw std::runtime_error("Mouvement inconnu");if(kind=="entree"&&delta<0)throw std::runtime_error("Entrée positive uniquement");if(kind!="inventaire"&&kind!="entree"&&delta>0)throw std::runtime_error("Sortie uniquement");Tx tx(*this);checkClock();Stmt s(db,"INSERT INTO stock_mov(item,qty,kind,ref) VALUES(?,?,?,?)");s.t(1,id);s.n(2,delta);s.t(3,kind);s.t(4,reason);s.done();auto mid=lastRow();if(delta>0)addLot(id,delta,0,false);else costOut(id,-delta,mid);tx.commit();}
 std::string purchase(const std::string& name,const std::string& phone,const std::string& no,const std::vector<PurchaseLine>& ls,Money paid){adminRequired();
 if(name.empty()||no.empty()||ls.empty())throw std::runtime_error("Fournisseur, numéro et lignes obligatoires");
 Money tot=0;for(const auto& l:ls){if(l.packs<=0||l.packs>1000000||l.size<=0||l.size>1000000||l.price<0||l.price>10000000||l.packs*l.size>1000000000||l.packs*l.price>1000000000-tot)throw std::runtime_error("Quantité ou prix invalide");tot+=l.packs*l.price;}
 if(paid<0||paid>tot)throw std::runtime_error("Montant payé entre 0 et le total du bon");Tx tx(*this);checkClock();auto sid=scalar("SELECT lower(hex(randomblob(16)))");
 {Stmt s(db,"INSERT OR IGNORE INTO suppliers(id,name,phone) VALUES(?,?,?)");s.t(1,sid);s.t(2,name);s.t(3,phone);s.done();}
 {Stmt s(db,"SELECT id FROM suppliers WHERE name=? AND phone=?");s.t(1,name);s.t(2,phone);s.row();sid=s.str(0);}
 {Stmt s(db,"SELECT id FROM purchases WHERE supplier_id=? AND number=?");s.t(1,sid);s.t(2,no);if(s.row())throw std::runtime_error("Bon déjà enregistré pour ce fournisseur");}
 auto id=scalar("SELECT lower(hex(randomblob(16)))");
 {Stmt s(db,"INSERT INTO purchases(id,supplier_id,number,total,paid) VALUES(?,?,?,?,?)");s.t(1,id);s.t(2,sid);s.t(3,no);s.n(4,tot);s.n(5,paid);s.done();}
 for(auto& l:ls){Stmt s(db,"INSERT INTO purchase_lines(purchase_id,item,packs,size,price) VALUES(?,?,?,?,?)");s.t(1,id);s.t(2,l.item);s.n(3,l.packs);s.n(4,l.size);s.n(5,l.price);s.done();Stmt m(db,"INSERT INTO stock_mov(item,qty,kind,ref) VALUES(?,?,'achat',?)");m.t(1,l.item);m.n(2,l.packs*l.size);m.t(3,id);m.done();addLot(l.item,l.packs*l.size,l.packs*l.price*100,true);}tx.commit();return id;}
 std::vector<Purchase> purchases(){Stmt s(db,"SELECT p.id,s.name,s.phone,p.number,p.time,p.total,p.paid+COALESCE((SELECT SUM(amount) FROM supplier_payments WHERE purchase_id=p.id),0) FROM purchases p JOIN suppliers s ON s.id=p.supplier_id ORDER BY p.rowid DESC");std::vector<Purchase> out;while(s.row())out.push_back({s.str(0),s.str(1),s.str(2),s.str(3),s.str(4),s.num(5),s.num(6)});return out;}
 void settle(const std::string& id,Money amount){adminRequired();Tx tx(*this);checkClock();Stmt q(db,"SELECT total-paid-COALESCE((SELECT SUM(amount) FROM supplier_payments WHERE purchase_id=p.id),0) FROM purchases p WHERE id=?");q.t(1,id);if(!q.row()||amount<=0||amount>q.num(0))throw std::runtime_error("Règlement invalide");Stmt s(db,"INSERT INTO supplier_payments(purchase_id,amount) VALUES(?,?)");s.t(1,id);s.n(2,amount);s.done();tx.commit();}
 
 CashSession cashSession(){auto sid=openId();if(!sid)return {};return sessionById(sid);}
 CashSession sessionById(Money id){Stmt s(db,"SELECT id,opening,begin,COALESCE(end,''),COALESCE(actual,0),COALESCE((SELECT SUM(r.total) FROM cash_sales c JOIN receipts r ON r.order_id=c.receipt WHERE c.session=x.id),0),COALESCE((SELECT SUM(amount) FROM expenses e WHERE e.session=x.id AND e.cash=1),0) FROM cash_sessions x WHERE id=?");s.n(1,id);if(!s.row())return {};return {s.num(0),s.num(1),s.num(5),s.num(6),s.num(4),s.str(2),s.str(3)};}
 void startCash(Money opening){adminRequired();if(opening<0||opening>1000000000)throw std::runtime_error("Fond de caisse invalide");Tx tx(*this);checkClock();if(openId())throw std::runtime_error("Caisse déjà ouverte");Stmt s(db,"INSERT INTO cash_sessions(opening) VALUES(?)");s.n(1,opening);s.done();tx.commit();}
 CashSession closeCash(Money actual){adminRequired();if(actual<0||actual>1000000000)throw std::runtime_error("Montant compté invalide");Tx tx(*this);checkClock();auto id=openId();if(!id)throw std::runtime_error("Aucune caisse ouverte");Stmt s(db,"UPDATE cash_sessions SET end=datetime('now','localtime'),actual=? WHERE id=? AND end IS NULL");s.n(1,actual);s.n(2,id);s.done();auto result=sessionById(id);tx.commit();return result;}
 std::vector<CashSession> closedCash(){Stmt s(db,"SELECT id FROM cash_sessions WHERE end IS NOT NULL ORDER BY id DESC LIMIT 20");std::vector<CashSession> v;while(s.row())v.push_back(sessionById(s.num(0)));return v;}
 void expense(const std::string& reason,Money amount,bool fromCash,bool isCharge){adminRequired();if(reason.empty()||amount<=0||amount>1000000000||(!isCharge&&!fromCash))throw std::runtime_error("Motif ou montant invalide");Tx tx(*this);checkClock();Stmt s(db,"INSERT INTO expenses(reason,amount,cash,charge,session) VALUES(?,?,?,?,NULLIF(?,0))");s.t(1,reason);s.n(2,amount);s.n(3,fromCash);s.n(4,isCharge);s.n(5,fromCash?ensureSession():0);s.done();tx.commit();}
 std::vector<Expense> expenses(){Stmt s(db,"SELECT time,reason,amount,cash,charge FROM expenses ORDER BY id DESC LIMIT 100");std::vector<Expense> v;while(s.row())v.push_back({s.str(0),s.str(1),s.num(2),s.num(3)!=0,s.num(4)!=0});return v;}
 std::string localDate(){return scalar("SELECT date('now','localtime')");}
 std::string periodStart(int period){return scalar(period==0?"SELECT date('now','localtime')":period==1?"SELECT date('now','localtime','-' || ((CAST(strftime('%w','now','localtime') AS INTEGER)+6)%7) || ' days')":period==2?"SELECT date('now','localtime','start of month')":"SELECT '0001-01-01'");}
 Bilan bilan(const std::string& from,const std::string& to){Bilan b;auto range=[&](const char* sql){Stmt s(db,sql);s.t(1,from);s.t(2,to);s.row();return s.num(0);};
 b.sales=range("SELECT COALESCE(SUM(total),0) FROM receipts WHERE date(time) BETWEEN ? AND ?");b.tickets=range("SELECT COUNT(*) FROM receipts WHERE date(time) BETWEEN ? AND ?");
 b.expenses=range("SELECT COALESCE(SUM(amount),0) FROM expenses WHERE charge=1 AND date(time) BETWEEN ? AND ?");
 b.purchases=range("SELECT COALESCE(SUM(total),0) FROM purchases WHERE date(time) BETWEEN ? AND ?");
 b.costCents=range("SELECT COALESCE(SUM(cost_cents),0) FROM consumption WHERE date(time) BETWEEN ? AND ?");
 b.unknown=range("SELECT COUNT(*) FROM consumption WHERE unknown_qty>0 AND date(time) BETWEEN ? AND ?");
 return b;}

};
inline std::vector<Product> catalogue(const std::string& path){std::ifstream f(path);if(!f)throw std::runtime_error("Catalogue absent");std::string line;std::getline(f,line);std::vector<Product> out;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();std::stringstream ss(line);std::vector<std::string> v;std::string field;while(std::getline(ss,field,';'))v.push_back(field);if(v.size()!=5)throw std::runtime_error("Catalogue invalide");out.push_back({v[0],v[1],v[2],v[4],std::stoll(v[3])});}return out;}
}
