setTimeout(function(){
 var R=[]; var W=document.documentElement.clientWidth, H=document.documentElement.clientHeight;
 function vis(e){ if(!e.offsetParent && getComputedStyle(e).position!=='fixed') return false; var r=e.getBoundingClientRect(); return r.width>0&&r.height>0&&getComputedStyle(e).visibility!=='hidden'; }
 function name(e){ var t=(e.textContent||'').trim().replace(/\s+/g,' ').slice(0,28); return e.tagName.toLowerCase()+(e.id?'#'+e.id:'')+(e.className&&typeof e.className==='string'?'.'+e.className.split(' ')[0]:'')+(t?' "'+t+'"':''); }
 function scroller(e,stop){ for(var a=e.parentElement;a&&a!==stop;a=a.parentElement){ var o=getComputedStyle(a); if(/auto|scroll|hidden/.test(o.overflow+o.overflowX+o.overflowY)) return true;} return false; }
 function checkScope(tag){
  var out=[];
  document.querySelectorAll('body *').forEach(function(e){ if(!vis(e)||e.closest('#pop,#menu,#toast')) return; var r=e.getBoundingClientRect(); if((r.right>W+1||r.bottom>H+1||r.left<-1)&&!scroller(e,document.body)) out.push('outside window: '+name(e)); });
  document.querySelectorAll('.card,#head,#filterRow,#tabs,#foot').forEach(function(c){ if(!vis(c)) return; var cr=c.getBoundingClientRect(), cs=getComputedStyle(c); cr={left:cr.left+Math.min(6,parseFloat(cs.paddingLeft)),right:cr.right-Math.min(6,parseFloat(cs.paddingRight)),top:cr.top,bottom:cr.bottom-Math.min(4,parseFloat(cs.paddingBottom))}; // v0.5.0: the rows too, and inside the edge, not only up to it
 c.querySelectorAll('*').forEach(function(e){ if(!vis(e)||scroller(e,c)) return; var r=e.getBoundingClientRect(); if(r.right>cr.right+2||r.bottom>cr.bottom+2||r.left<cr.left-2||r.top<cr.top-2) out.push('outside its card: '+name(e)); }); });
  document.querySelectorAll('button,.lbl,.hint,span,.kv').forEach(function(e){ if(!vis(e)||e.closest('#pop,#menu')) return; var o=getComputedStyle(e); if(e.children.length===0 && (e.scrollWidth>e.clientWidth+2) && /hidden|clip/.test(o.overflow+o.overflowX) && e.textContent.trim()) out.push('text cut off: '+name(e)); });
  var ctl=[...document.querySelectorAll('button,.knob>*,.seg,input,select,canvas')].filter(function(e){return vis(e)&&!e.closest('#pop,#menu')&&!e.closest('.seg')||e.classList.contains('seg');});
  for(var i=0;i<ctl.length;i++)for(var j=i+1;j<ctl.length;j++){ var a=ctl[i],b=ctl[j]; if(a.contains(b)||b.contains(a)) continue; var A=a.getBoundingClientRect(),B=b.getBoundingClientRect(); var ox=Math.min(A.right,B.right)-Math.max(A.left,B.left), oy=Math.min(A.bottom,B.bottom)-Math.max(A.top,B.top); if(ox>3&&oy>3) out.push('overlap: '+name(a)+' / '+name(b)); }
  var seen={}; out.forEach(function(x){ if(!seen[x]){ seen[x]=1; R.push(tag+': '+x);} });
 }
 var tabs=['character','roll','resonator','space','weather','droplet','lfos','mod','follower','snap','time','spectral'];
 selectTap(1);
 // v0.5.0: with a tap picked and without, as loaded, and with every setting at its top and bottom (the longest values)
 function all(to){ Object.values(S.byName).forEach(function(p){ p.v=p[to]; p.t=''; fire(p.id); }); }
 [['',null],[' (no tap)',null],[' (max)','max'],[' (min)','min']].forEach(function(q){ if(q[0]===' (no tap)'){ S.sel=-1; showTap(); } else selectTap(1); if(q[1]) all(q[1]);
  tabs.forEach(function(k){ S.tab=k; buildTabs(); buildPage(); checkScope(k+q[0]); }); });
 // pop-ups
 var pops=[['options',function(){$('optBtn').click();}],['presets',function(){$('presetBtn').click();}],['count-in',function(){$('tapMore').click();}],['follow',function(){$('followBtn').click();}],['filter menu',function(){$('filterRow').querySelector('[data-pop]').click();}],['tap more',function(){var b=[...document.querySelectorAll('#tapCard button')].find(function(x){return x.textContent==='⋯'||x.textContent==='···';}); if(b) b.click();}]];
 S.tab='character'; buildTabs(); buildPage();
 pops.forEach(function(p){ try{ p[1](); }catch(e){ R.push(p[0]+': could not open ('+e.message+')'); return; } ['#pop','#menu'].forEach(function(s){ var m=document.querySelector(s); if(m&&getComputedStyle(m).display!=='none'){ var r=m.getBoundingClientRect(); if(r.right>W+1||r.bottom>H+1||r.left<-1||r.top<-1) R.push(p[0]+': the pop-up runs outside the window ('+Math.round(r.left)+','+Math.round(r.top)+' '+Math.round(r.width)+'x'+Math.round(r.height)+')'); } }); closePop(); if(window.closeMenu) closeMenu(); });
 // contrast, every skin, light and dark
 function lum(c){ var m=c.match(/[\d.]+/g); if(!m) return 1; var v=m.slice(0,3).map(function(x){x=x/255;return x<=0.03928?x/12.92:Math.pow((x+0.055)/1.055,2.4);}); return 0.2126*v[0]+0.7152*v[1]+0.0722*v[2]; }
 function bgOf(e){ for(var a=e;a;a=a.parentElement){ var b=getComputedStyle(a).backgroundColor; if(b&&!/rgba\(0, 0, 0, 0\)|transparent/.test(b)) return b; } return 'rgb(255,255,255)'; }
 S.tab='weather'; buildTabs(); buildPage();
 for(var sk=0;sk<SKINS.length;sk++) for(var md=0;md<2;md++){ S.opts=[0,sk,md]; applySkin(); var low=[];
   document.querySelectorAll('button,.lbl,.hint,.kv,span,.kl').forEach(function(e){ if(!vis(e)||e.children.length||!e.textContent.trim()) return; var cs=getComputedStyle(e); if(parseFloat(cs.opacity)<0.9) return; var l1=lum(cs.color),l2=lum(bgOf(e)); var cr=(Math.max(l1,l2)+0.05)/(Math.min(l1,l2)+0.05); if(cr<3) low.push(name(e)+' '+cr.toFixed(1)); });
   var seen={}; low=low.filter(function(x){var k=x.replace(/ [\d.]+$/,''); if(seen[k]) return false; seen[k]=1; return true;}); if(low.length) R.push('contrast below 3:1 in '+SKINS[sk][0]+(md?' dark':' light')+' ('+low.length+'): '+low.slice(0,6).join('; ')); }
 var e=document.createElement('pre');e.id='ut';e.textContent=R.join('\n')+'\nTOTAL '+R.length+'\nERRS '+JSON.stringify(window.__errs);document.body.append(e);
},400);
