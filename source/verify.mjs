// plays every puzzle in the finished file with the shipped WebAssembly: solver's line vs best reply and vs random replies
import fs from 'fs';const t=fs.readFileSync('dist/index.html','utf8');
const BANK=JSON.parse(t.match(/,BANK=(\[.*?\]),WASM=/s)[1]),wasm=Buffer.from(t.match(/WASM="([^"]+)"/)[1],'base64');
const part=+process.argv[2]||0,of=+process.argv[3]||1;
const E=(await WebAssembly.instantiate(wasm)).instance.exports,U=()=>new Uint8Array(E.memory.buffer),TOP=(158+50)*2;
const drop=[];let rmax=0,rslow=0,bad=[],slow=0,games=0,max=0;let seed=9;const rnd=n=>{seed=(seed*1103515245+12345)&0x7fffffff;return (seed>>8)%n};
const mv=i=>{const p=E.mv()+i*4;return U().slice(p,p+4)};
for(let k=part;k<BANK.length;k+=of){const p=BANK[k],s=Uint8Array.from(Buffer.from(p.s,'base64'));
 // claim check: is there lethal on turn 1?
 const h1=s.slice();h1[TOP+3]=1;U().set(h1,E.st());E.ttclear();const l=E.solve(40000);if(l!==(p.k==1?1:0))bad.push([p.id,'lethal claim',l,p.k]);
 const p0=max;max=0;for(let g=0;g<2;g++){U().set(s,E.st());if(!g)E.ttclear();let n=0;while(!U()[E.st()+TOP+2]&&n++<200){if(E.who()==0){const a=performance.now();const i=E.best(9000);const d=performance.now()-a;if(d>max)max=d;if(d>4000)slow++;if(i<0){bad.push([p.id,'lost the win',g,n]);break}E.apply(...mv(i))}else if(g==0){const a=performance.now();const i=E.reply(700);const d=performance.now()-a;if(d>rmax)rmax=d;if(d>3000)rslow++;E.apply(...mv(i))}else{const c=E.legal(g==3?1:0);E.apply(...mv(rnd(c)))}}
  games++;const o=U()[E.st()+TOP+2];if(o!=1&&!bad.some(b=>b[0]==p.id))bad.push([p.id,'not won',g,o])}if(max>7000)drop.push(p.id);if(max<p0)max=p0}
console.log(JSON.stringify({puzzles:BANK.length,part,games,bad,drop,slow,maxMs:Math.round(max),rslow,rmax:Math.round(rmax)}));
