// Frontend SPA with PKR pricing (client-side conversion)
const API_BASE = 'http://localhost:18080';
let USD_TO_PKR = Number(localStorage.getItem('shoply_rate')) || 280.0;

const state = {
  products: [],
  cart: JSON.parse(localStorage.getItem('shoply_cart')||'[]'),
  wishlist: JSON.parse(localStorage.getItem('shoply_wish')||'[]'),
  currency: localStorage.getItem('shoply_currency') || 'PKR'
};

function currencyFormat(value){
  if(state.currency === 'PKR') return '₨' + Math.round(value * USD_TO_PKR);
  return '$' + value.toFixed(2);
}

function saveState(){
  localStorage.setItem('shoply_cart', JSON.stringify(state.cart));
  localStorage.setItem('shoply_wish', JSON.stringify(state.wishlist));
  localStorage.setItem('shoply_currency', state.currency);
  document.getElementById('cartCount').textContent = state.cart.length;
}

async function fetchProducts(q){
  try{
    const url = q? `${API_BASE}/search?q=${encodeURIComponent(q)}` : `${API_BASE}/products`;
    const res = await fetch(url,{mode:'cors'});
    if(!res.ok) throw new Error('network');
    const data = await res.json();
    state.products = data.products || data;
  }catch(e){
    state.products = demoProducts();
  }
}

function demoProducts(){
  return [
    {id:1,title:'Floral Summer Dress',price:29.99,category:'Women',img:'https://picsum.photos/seed/d1/600/600',desc:'Lightweight and breathable.'},
    {id:2,title:'Casual T-Shirt',price:14.5,category:'Men',img:'https://picsum.photos/seed/d2/600/600',desc:'Soft cotton tee.'},
    {id:3,title:'Running Sneakers',price:59.0,category:'Shoes',img:'https://picsum.photos/seed/d3/600/600',desc:'Comfortable daily runners.'},
    {id:4,title:'Minimalist Watch',price:89.9,category:'Accessories',img:'https://picsum.photos/seed/d4/600/600',desc:'Sleek design with leather band.'},
    {id:5,title:'Classic Denim Jeans',price:49.99,category:'Men',img:'https://picsum.photos/seed/d5/600/600',desc:'Perfect fit and comfort.'},
    {id:6,title:'Elegant Handbag',price:79.99,category:'Accessories',img:'https://picsum.photos/seed/d6/600/600',desc:'Stylish leather bag.'},
    {id:7,title:'Sports Jacket',price:64.99,category:'Women',img:'https://picsum.photos/seed/d7/600/600',desc:'Breathable athletic wear.'},
    {id:8,title:'Casual Shoes',price:44.99,category:'Shoes',img:'https://picsum.photos/seed/d8/600/600',desc:'Everyday comfort shoes.'}
  ];
}

function renderHome(){
  const view = document.getElementById('view');
  view.innerHTML = `
    <section class="hero">
      <div class="hero-left">
        <h1>New arrivals — shop the latest looks</h1>
        <p>Affordable fashion and fast delivery across Pakistan.</p>
        <p><a href="#/products" class="btn">Shop Now</a></p>
      </div>
      <div class="hero-right"><img src="https://picsum.photos/seed/hero/600/400" alt="hero" style="width:100%;border-radius:8px"/></div>
    </section>

    <section class="features">
      <div class="feature"><strong>Free shipping</strong><div class="meta">On orders over ₨5000</div></div>
      <div class="feature"><strong>Easy returns</strong><div class="meta">30-day return policy</div></div>
      <div class="feature"><strong>Secure payments</strong><div class="meta">Multiple payment options</div></div>
    </section>

    <section>
      <h3>Featured products</h3>
      <div id="featuredGrid" class="featured-grid"></div>
    </section>
  `;
  renderProductsGrid('featuredGrid');
}

function renderProductsPage(){
  const view = document.getElementById('view');
  view.innerHTML = `
    <section class="products">
      <h2>All Products</h2>
      <div id="productsGrid" class="grid"></div>
    </section>
  `;
  renderProductsGrid('productsGrid');
}

function renderProductsGrid(containerId){
  const container = document.getElementById(containerId);
  if(!container) return;
  container.innerHTML = '';
  state.products.forEach(p=>{
    const card = document.createElement('div');
    card.className='card';
    card.innerHTML = `
      <img src="${p.img}" alt="${p.title}">
      <div class="title">${escapeHtml(p.title)}</div>
      <div class="meta">${p.category||''}</div>
      <div class="price">${currencyFormat(p.price)}</div>
      <div class="actions">
        <button class="btn" data-id="${p.id}" onclick="addToCart(${p.id})">Add</button>
        <button class="btn ghost" onclick="goToProduct(${p.id})">View</button>
      </div>
    `;
    container.appendChild(card);
  });
}

function renderAbout(){
  document.getElementById('view').innerHTML = `
    <section>
      <h2>About Shoply</h2>
      <p>Shoply is a modern e-commerce platform offering the latest fashion, accessories, and footwear at affordable prices across Pakistan.</p>
      <p>We deliver fast, accept returns within 30 days, and provide secure checkout.</p>
    </section>
  `;
}

function renderContact(){
  document.getElementById('view').innerHTML = `
    <section>
      <h2>Contact Us</h2>
      <p><strong>Email:</strong> support@shoply.pk</p>
      <p><strong>Phone:</strong> +92-300-1234567</p>
      <p><strong>Address:</strong> Karachi, Pakistan</p>
    </section>
  `;
}

function renderProductDetail(id){
  const p = findProduct(id);
  if(!p) return goTo('/products');
  document.getElementById('view').innerHTML = `
    <section>
      <div style="display:flex;gap:16px;align-items:flex-start">
        <img src="${p.img}" style="width:360px;height:360px;object-fit:cover;border-radius:8px"/>
        <div>
          <h2>${escapeHtml(p.title)}</h2>
          <div class="meta">${p.category||''}</div>
          <div style="font-size:22px;color:var(--accent);font-weight:700">${currencyFormat(p.price)}</div>
          <p style="margin-top:12px;color:var(--muted)">${escapeHtml(p.desc||'')}</p>
          <div style="margin-top:12px"><button class="btn" onclick="addToCart(${p.id})">Add to cart</button></div>
        </div>
      </div>
    </section>
  `;
}

function escapeHtml(s){
  return String(s||'').replace(/[&<>"']/g,m=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]));
}

function findProduct(id){
  return state.products.find(x=>x.id===id) || demoProducts().find(x=>x.id===id);
}

function addToCart(id){
  const p = findProduct(id);
  if(!p) return;
  const existing = state.cart.find(c=>c.id===p.id);
  if(existing) existing.qty = (existing.qty||1)+1;
  else state.cart.push({id:p.id,title:p.title,price:p.price,qty:1});
  saveState();
  renderCart();
}

function goToProduct(id){
  location.hash = `#/product/${id}`;
}

function goTo(path){
  location.hash = `#${path}`;
}

function renderCart(){
  const list = document.getElementById('cartItems');
  if(!list) return;
  list.innerHTML='';
  let total = 0;
  state.cart.forEach(c=>{
    total += c.price * (c.qty||1);
    const el = document.createElement('div');
    el.style.padding='8px 0';
    const itemVal = state.currency==='PKR' ? '₨'+Math.round(c.price*(c.qty||1)*USD_TO_PKR) : '$'+(c.price*(c.qty||1)).toFixed(2);
    el.innerHTML = `<div style="display:flex;justify-content:space-between"><div>${escapeHtml(c.title)} x${c.qty||1}</div><div>${itemVal}</div></div>`;
    list.appendChild(el);
  });
  const formatted = state.currency==='PKR' ? '₨'+Math.round(total*USD_TO_PKR) : '$'+total.toFixed(2);
  document.getElementById('cartTotal').textContent = formatted;
  document.getElementById('cartCount').textContent = state.cart.length;
}

function toggleCart(){
  document.getElementById('cartPanel').classList.toggle('hidden');
}

async function doSearch(){
  const q = document.getElementById('searchInput').value.trim();
  await fetchProducts(q);
  onHashChange();
}

function onHashChange(){
  const h = location.hash.replace('#','') || '/';
  const parts = h.split('/').filter(Boolean);
  if(parts.length===0) return renderHome();
  if(parts[0]==='products') return renderProductsPage();
  if(parts[0]==='about') return renderAbout();
  if(parts[0]==='contact') return renderContact();
  if(parts[0]==='product' && parts[1]) return renderProductDetail(Number(parts[1]));
  return renderHome();
}

async function init(){
  document.getElementById('searchBtn').addEventListener('click', doSearch);
  document.getElementById('searchInput').addEventListener('keyup', (e)=>{ if(e.key==='Enter') doSearch(); });
  document.getElementById('modalClose').addEventListener('click', ()=>document.getElementById('productModal').classList.add('hidden'));
  document.getElementById('cartBtn').addEventListener('click', toggleCart);
  document.getElementById('checkoutBtn').addEventListener('click', ()=>alert('Checkout simulated.'));
  document.getElementById('currencySelect').value = state.currency;
  document.getElementById('currencySelect').addEventListener('change', (e)=>{
    state.currency = e.target.value;
    saveState();
    onHashChange();
  });

  const rateInput = document.getElementById('rateInput');
  if(rateInput){
    rateInput.value = USD_TO_PKR;
    rateInput.addEventListener('change', (e)=>{
      const v = Number(e.target.value) || USD_TO_PKR;
      USD_TO_PKR = v;
      localStorage.setItem('shoply_rate', String(USD_TO_PKR));
      renderCart();
      onHashChange();
    });
  }

  async function checkBackend(){
    const el = document.getElementById('backendStatus');
    if(!el) return;
    try{
      const res = await fetch(API_BASE + '/status', {mode:'cors'});
      if(res.ok){
        el.style.color = '#2ecc71';
        el.title = 'Backend: online';
        return true;
      }
    }catch(_){}
    try{
      const r2 = await fetch(API_BASE + '/products', {mode:'cors'});
      if(r2.ok){
        el.style.color = '#2ecc71';
        el.title = 'Backend: online';
        return true;
      }
    }catch(_){}
    el.style.color = '#c0392b';
    el.title = 'Backend: offline';
    return false;
  }
  await checkBackend();
  setInterval(checkBackend, 15000);

  await fetchProducts();
  window.addEventListener('hashchange', onHashChange);
  if(!location.hash) location.hash = '#/';
  onHashChange();
  renderCart();
}

window.addToCart = addToCart;
window.goToProduct = goToProduct;
window.goTo = goTo;
window.addEventListener('load', init);
