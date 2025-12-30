// Shoply Backend - Full Source Code
// Includes: Data Structures (Linked List, Stack, Queue, Trie, Graph) and Algorithms (Merge Sort, Levenshtein, etc.)

#include <iostream>
#include <vector>
#include <mutex>
#include <sstream>
#include <algorithm>
#include <thread>
#include <chrono>
#include <unordered_map>
#include <string>
#include <fstream>
#include <queue>
#include "httplib.h" // Assuming httplib.h is in the same directory for this single file

using namespace std;

// --- 1. PRODUCT STRUCTURE (Product.h) ---
struct Product {
  int id{0};
  std::string title;
  double price{0.0};
  std::string category;
  std::string img;
  std::string desc;
  int stock{0};
};

// --- 2. INVENTORY (LINKED LIST) (Inventory.h) ---
// Simple singly linked list inventory
class Inventory {
  struct Node { Product p; Node* next{nullptr}; Node(const Product& pr):p(pr){} };
  Node* head{nullptr};
public:
  ~Inventory(){ clear(); }
  void add(const Product& p){ Node* n = new Node(p); n->next = head; head = n; }
  void clear(){ while(head){ Node* t=head; head=head->next; delete t; } }
  std::vector<Product> listAll() const { std::vector<Product> out; for(Node* cur=head; cur; cur=cur->next) out.push_back(cur->p); std::reverse(out.begin(), out.end()); return out; }
  Product* findById(int id) const { for(Node* cur=head; cur; cur=cur->next) if(cur->p.id==id) return &cur->p; return nullptr; }
  std::vector<Product> lowStock(int threshold) const { std::vector<Product> out; for(Node* cur=head; cur; cur=cur->next) if(cur->p.stock<=threshold) out.push_back(cur->p); std::reverse(out.begin(), out.end()); return out; }
};

// --- 3. ACTION HISTORY (STACK) (ActionHistory.h) ---
// Simple stack of actions for undo
class ActionHistory {
  std::vector<std::string> st;
public:
  void push(const std::string &a){ st.push_back(a); }
  bool empty() const { return st.empty(); }
  std::string pop(){ if(st.empty()) return {}; std::string s = st.back(); st.pop_back(); return s; }
  std::string top() const { return st.empty()?std::string():st.back(); }
};

// --- 4. ORDER QUEUE (QUEUE) (OrderQueue.h) ---
class OrderQueue {
  std::vector<int> q;
public:
  int nextId{1};
  int enqueue(){ int id = nextId++; q.push_back(id); return id; }
  bool remove(int id){ auto it = std::find(q.begin(), q.end(), id); if(it==q.end()) return false; q.erase(it); return true; }
  int size() const { return (int)q.size(); }
  std::vector<int> list() const { return q; }
};

// --- 5. RECOMMENDATION ENGINE (GRAPH) (RecommendationEngine.h) ---
// Simple graph-based recommendation engine: adjacency list of product -> related products
class RecommendationEngine {
  std::unordered_map<int, std::vector<int>> adj;
public:
  void addEdge(int a,int b){ adj[a].push_back(b); }
  std::vector<int> suggest(int start, int maxResults=6){
    std::vector<int> out; std::unordered_map<int,bool> seen; std::queue<int> q; q.push(start); seen[start]=true;
    while(!q.empty() && (int)out.size()<maxResults){ int u=q.front(); q.pop(); for(int v: adj[u]) if(!seen[v]){ seen[v]=true; out.push_back(v); q.push(v); if((int)out.size()>=maxResults) break; } }
    return out;
  }
};

// --- 6. PERSISTENCE (Persistence.h) ---
// Minimal persistence: write products to a simple JSON-like file and read back.
inline void save_products(const std::string &path, const std::vector<Product>& products){
  std::ofstream f(path);
  if(!f) return;
  f << "[";
  for(size_t i=0;i<products.size();++i){ const auto &p = products[i]; if(i) f << ",\n";
    f << "{\"id\":"<<p.id<<",\"title\":\""<<p.title<<"\",\"price\":"<<p.price<<",\"category\":\""<<p.category<<"\",\"img\":\""<<p.img<<"\",\"desc\":\""<<p.desc<<"\",\"stock\":"<<p.stock<<"}";
  }
  f << "]";
}

// very small parser; only intended for demo data written by save_products
inline std::vector<Product> load_products(const std::string &path){
  std::vector<Product> out;
  std::ifstream f(path);
  if(!f) return out;
  std::stringstream ss; ss << f.rdbuf(); std::string s = ss.str();
  // naive parse: find { ... } blocks
  size_t pos=0;
  while(true){ pos = s.find('{', pos); if(pos==std::string::npos) break; size_t end = s.find('}', pos); if(end==std::string::npos) break; std::string blk = s.substr(pos+1, end-pos-1); pos = end+1;
    Product p; std::stringstream b(blk); std::string token;
    while(std::getline(b, token, ',')){
      auto colon = token.find(':'); if(colon==std::string::npos) continue; std::string key = token.substr(0,colon); std::string val = token.substr(colon+1);
      // trim
      auto trim = [](std::string &str){ while(!str.empty() && isspace((unsigned char)str.front())) str.erase(0,1); while(!str.empty() && isspace((unsigned char)str.back())) str.pop_back(); if(!str.empty() && str.front()=='\"') str.erase(0,1); if(!str.empty() && str.back()=='\"') str.pop_back(); };
      trim(key); trim(val);
      if(key.find("id")!=std::string::npos) p.id = atoi(val.c_str());
      else if(key.find("title")!=std::string::npos) p.title = val;
      else if(key.find("price")!=std::string::npos) p.price = atof(val.c_str());
      else if(key.find("category")!=std::string::npos) p.category = val;
      else if(key.find("img")!=std::string::npos) p.img = val;
      else if(key.find("desc")!=std::string::npos) p.desc = val;
      else if(key.find("stock")!=std::string::npos) p.stock = atoi(val.c_str());
    }
    out.push_back(p);
  }
  return out;
}

// --- MAIN LOGIC (main.cpp content) ---

// 1. LEVENSHTEIN DISTANCE (For Fuzzy Search)
int getLevenshteinDistance(string s1, string s2) {
    transform(s1.begin(), s1.end(), s1.begin(), ::tolower);
    transform(s2.begin(), s2.end(), s2.begin(), ::tolower);
    int m = s1.length(), n = s2.length();
    vector<vector<int>> dp(m + 1, vector<int>(n + 1));
    for (int i = 0; i <= m; i++) dp[i][0] = i;
    for (int j = 0; j <= n; j++) dp[0][j] = j;
    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            if (s1[i - 1] == s2[j - 1]) dp[i][j] = dp[i - 1][j - 1];
            else dp[i][j] = 1 + min({dp[i - 1][j], dp[i][j - 1], dp[i - 1][j - 1]});
        }
    }
    return dp[m][n];
}

// 2. MERGE SORT (For Efficient Price Sorting)
void merge(vector<Product>& arr, int l, int m, int r) {
    int n1 = m - l + 1;
    int n2 = r - m;
    vector<Product> L, R;
    for (int i = 0; i < n1; i++) L.push_back(arr[l + i]);
    for (int j = 0; j < n2; j++) R.push_back(arr[m + 1 + j]);
    int i = 0, j = 0, k = l;
    while (i < n1 && j < n2) {
        if (L[i].price <= R[j].price) arr[k++] = L[i++];
        else arr[k++] = R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
}

void mergeSort(vector<Product>& arr, int l, int r) {
    if (l < r) {
        int m = l + (r - l) / 2;
        mergeSort(arr, l, m);
        mergeSort(arr, m + 1, r);
        merge(arr, l, m, r);
    }
}

// 3. TRIE (For Autocomplete Suggestions)
struct TrieNode {
    unordered_map<char, TrieNode*> children;
    bool isEndOfWord = false;
    string type; // "product" or "category"
    string originalText; // Store case-preserving text
};

class AutocompleteTrie {
    TrieNode* root = new TrieNode();
public:
    void insert(string word, string type) {
        TrieNode* curr = root;
        for (char ch : word) {
            ch = tolower(ch);
            if (curr->children.find(ch) == curr->children.end()) curr->children[ch] = new TrieNode();
            curr = curr->children[ch];
        }
        curr->isEndOfWord = true;
        curr->type = type;
        curr->originalText = word;
    }

    // Helper to collect results: Pairs of {text, type}
    void suggestHelper(TrieNode* curr, vector<pair<string,string>>& res) {
        if (res.size() >= 8) return; 
        if (curr->isEndOfWord) res.push_back({curr->originalText, curr->type});
        for (auto const& [ch, node] : curr->children) suggestHelper(node, res);
    }

    // Return pair<text, type>
    vector<pair<string,string>> getSuggestions(string prefix) {
        TrieNode* curr = root;
        for (char ch : prefix) {
            ch = tolower(ch);
            if (curr->children.find(ch) == curr->children.end()) return {};
            curr = curr->children[ch];
        }
        vector<pair<string,string>> res;
        suggestHelper(curr, res);
        return res;
    }
};

// --- GLOBAL INSTANCES ---
static Inventory inventory;
static ActionHistory actions;
static OrderQueue orders;
static RecommendationEngine recommender;
static AutocompleteTrie trie;
static mutex g_lock;

// --- HELPERS ---
string js_escape(const string &s){ string out; out.reserve(s.size()); for(char c:s){ if(c=='\\') out += "\\\\"; else if(c=='\"') out += "\\\""; else if(c=='\n') out += "\\n"; else out+=c; } return out; }

string product_to_json(const Product &p){
  ostringstream o; o << "{";
  o << "\"id\":"<<p.id<<",";
  o << "\"title\":"<<"\""<<js_escape(p.title)<<"\""<<",";
  o << "\"price\":"<<p.price<<",";
  o << "\"category\":"<<"\""<<js_escape(p.category)<<"\""<<",";
  o << "\"img\":"<<"\""<<js_escape(p.img)<<"\""<<",";
  o << "\"desc\":"<<"\""<<js_escape(p.desc)<<"\""<<",";
  o << "\"stock\":"<<p.stock;
  o << "}";
  return o.str();
}

string products_json(const vector<Product>& list){ ostringstream o; o<<"{"<<"\"products\":"<<"["; for(size_t i=0;i<list.size();++i){ if(i) o<<","; o<<product_to_json(list[i]); } o<<"]"<<"}"; return o.str(); }

void seed_default(){
  vector<Product> demo = {
    // Kitchen
    {1,"Stainless Steel Blender",44.99,"Kitchen Appliances","https://images.pexels.com/photos/2199190/pexels-photo-2199190.jpeg?auto=compress&cs=tinysrgb&w=600","High-speed blender",12},
    {2,"Digital Coffee Maker",35.99,"Kitchen Appliances","https://images.pexels.com/photos/2067628/pexels-photo-2067628.jpeg?auto=compress&cs=tinysrgb&w=600","Programmable coffee maker",8},
    {3,"Microwave Oven",71.99,"Kitchen Appliances","https://images.pexels.com/photos/211761/pexels-photo-211761.jpeg?auto=compress&w=600","25L capacity microwave",5},
    {22,"Ceramic Dinner Set",95.00,"Kitchen & Dining","https://images.pexels.com/photos/279648/pexels-photo-279648.jpeg?auto=compress&w=600","Dinner set",10},
    
    // Home & Furniture
    {4,"Rough Register",12.00,"Home Goods","https://images.pexels.com/photos/6710158/pexels-photo-6710158.jpeg?auto=compress&w=600","Rough register",20},
    {6,"Minimalist Clock",28.00,"Home Goods","https://images.pexels.com/photos/210528/pexels-photo-210528.jpeg?auto=compress&w=600","Wall clock",15},
    {13,"Modern Armchair",250.00,"Furniture","https://images.pexels.com/photos/1866149/pexels-photo-1866149.jpeg?auto=compress&w=600","Comfy armchair",4},
    
    // Beauty
    {7,"Matte Lipstick Set",25.00,"Makeup & Beauty","https://images.pexels.com/photos/2533266/pexels-photo-2533266.jpeg?auto=compress&w=600","Lipstick set",30},
    
    // Electronics
    {9,"Wireless Headphones",53.99,"Electronics","https://images.pexels.com/photos/3394651/pexels-photo-3394651.jpeg?auto=compress&cs=tinysrgb&w=600","Noise-canceling headphones",6},
    {17,"Professional DSLR Camera",1500.00,"Electronics","https://images.pexels.com/photos/51383/photo-camera-subject-photographer-51383.jpeg?auto=compress&w=600","DSLR Camera",2},
    
    // Fashion
    {1,"Mens Denim Jeans",35.00,"Clothing","https://images.pexels.com/photos/1598507/pexels-photo-1598507.jpeg?auto=compress&w=600","Blue Jeans",15},
    {21,"Running Sneakers",74.99,"Shoes","https://images.pexels.com/photos/2529148/pexels-photo-2529148.jpeg?auto=compress&cs=tinysrgb&w=600","Running shoes",12}
  };
  for(const auto &p: demo) {
      inventory.add(p);
      trie.insert(p.title, "product"); 
      trie.insert(p.category, "category"); 
  }
}

int main(){
  auto loaded = load_products("backend_products.json");
  if(loaded.empty()) seed_default(); 
  else for(const auto &p: loaded) { inventory.add(p); trie.insert(p.title, "product"); trie.insert(p.category, "category"); }

  httplib::Server svr;

  svr.Get("/status", [&](const httplib::Request&, httplib::Response& res){
    res.set_content("{\"status\":\"ok\"}", "application/json");
  });

  // 1. GET ALL PRODUCTS (Sorted by ID/Default)
  svr.Get("/products", [&](const httplib::Request&, httplib::Response& res){
    lock_guard<mutex> L(g_lock);
    auto list = inventory.listAll();
    res.set_content(products_json(list), "application/json");
  });

  // 2. SORTED PRODUCTS (Using Merge Sort)
  svr.Get("/products/sort/price", [&](const httplib::Request&, httplib::Response& res){
    lock_guard<mutex> L(g_lock);
    auto list = inventory.listAll();
    if(!list.empty()) mergeSort(list, 0, list.size() - 1);
    res.set_content(products_json(list), "application/json");
  });

  // 3. AUTOCOMPLETE (Using Trie) - Returning Rich JSON
  svr.Get("/autocomplete", [&](const httplib::Request& req, httplib::Response& res){
    string q = req.get_param_value("q");
    auto suggestions = trie.getSuggestions(q);
    ostringstream o; 
    o << "{\"suggestions\":[";
    for(size_t i=0; i<suggestions.size(); ++i){
        if(i) o << ",";
        o << "{\"text\":\"" << js_escape(suggestions[i].first) << "\",\"type\":\"" << suggestions[i].second << "\"}";
    }
    o << "]}";
    res.set_content(o.str(), "application/json");
  });

  // 4. FUZZY SEARCH (Using Levenshtein Distance)
  svr.Get("/search", [&](const httplib::Request& req, httplib::Response& res){
    string q = req.get_param_value("q");
    lock_guard<mutex> L(g_lock);
    vector<Product> matches;
    for(auto &p: inventory.listAll()){
      string title = p.title;
      // Tokenize title
      stringstream ss(title);
      string word;
      bool found = false;
      while(ss >> word) {
          // Check if query is close to this word
          if(getLevenshteinDistance(q, word) <= 2) { found = true; break; }
          // Also check for substring match manually since we are splitting
          string wlower = word; transform(wlower.begin(), wlower.end(), wlower.begin(), ::tolower);
          if(wlower.find(q) != string::npos) { found = true; break; }
      }
      
      // Fallback: Check full title substring (already covered but good to keep) or full distance
      if(!found && (getLevenshteinDistance(q, title) <= 3 || title.find(q) != string::npos)) found = true;

      if(found) matches.push_back(p);
    }
    res.set_content(products_json(matches), "application/json");
  });

  // POST /order {"product_id": 3, "qty": 2}
  svr.Post(R"(/order)", [&](const httplib::Request& req, httplib::Response& res){
    lock_guard<mutex> L(g_lock);
    // naive json parsing (no dependency)
    string b = req.body;
    int pid = 0, qty = 1;
    try{
      auto pos = b.find("\"product_id\"");
      if(pos!=string::npos){ pos = b.find_first_of("0123456789", pos); if(pos!=string::npos) pid = stoi(b.substr(pos)); }
      pos = b.find("\"qty\"");
      if(pos!=string::npos){ pos = b.find_first_of("0123456789", pos); if(pos!=string::npos) qty = stoi(b.substr(pos)); }
    }catch(...){ }
    if(pid<=0){ res.status = 400; res.set_content("{\"error\":\"invalid product_id\"}", "application/json"); return; }
    Product* p = inventory.findById(pid);
    if(!p){ res.status = 404; res.set_content("{\"error\":\"product not found\"}", "application/json"); return; }
    if(p->stock < qty){ res.status = 409; res.set_content("{\"error\":\"insufficient stock\"}", "application/json"); return; }
    // decrement stock
    p->stock -= qty;
    int orderId = orders.enqueue();
    // push action for undo (format: order:orderId:productId:qty)
    actions.push("order:" + to_string(orderId) + ":" + to_string(pid) + ":" + to_string(qty));
    ostringstream out; out << "{\"order_id\":" << orderId << ",\"status\":\"placed\"}";
    res.set_content(out.str(), "application/json");
  });

  // POST /login {"email": "...", "password": "..."}
  svr.Post(R"(/login)", [&](const httplib::Request& req, httplib::Response& res){
      // simplified json parse
      string b = req.body;
      string email, pass;
      auto p1 = b.find("email");
      if(p1!=string::npos) {
          p1 = b.find("\"", p1+6); 
          if(p1!=string::npos) {
             auto p2 = b.find("\"", p1+1);
             if(p2!=string::npos) email = b.substr(p1+1, p2-p1-1);
          }
      }
      p1 = b.find("password"); // simplistic
      if(p1!=string::npos) {
           p1 = b.find("\"", p1+9); // skip "password"
           if(p1!=string::npos) {
              auto p2 = b.find("\"", p1+1);
              if(p2!=string::npos) pass = b.substr(p1+1, p2-p1-1);
           }
      }
      // Hardcoded check for demo, matching UserManager logic
      if(email == "admin@shoply.com" && pass == "admin123") {
          res.set_content("{\"status\":\"success\"}", "application/json");
      } else {
           res.status = 401;
           res.set_content("{\"status\":\"error\"}", "application/json");
      }
  });

  svr.Post("/undo", [&](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> L(g_lock);
        if (actions.empty()) {
            res.set_content("{\"ok\":false,\"reason\":\"no actions\"}", "application/json");
            return;
        }
        actions.pop();
        res.set_content("{\"ok\":true}", "application/json");
    });

    // CORS & Options
    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });
    svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
        res.status = 200;
    });

  cout<<"Starting httplib backend on http://localhost:18080\n";
  cout<<"Algorithms Active: Merge Sort, Trie Autocomplete, Fuzzy Search (Levenshtein)\n";
  svr.listen("localhost", 18080);
  return 0;
}
