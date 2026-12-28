// Exercise production AS3 method bodies with a minimal display-list/native stub.
// This is not a Fallout 4/Scaleform runtime or a test of third-party art assets.
import fs from "node:fs";
import vm from "node:vm";
import assert from "node:assert/strict";
const AS = fs.readFileSync(new URL("../src/as3/aozora/extractor/AozoraItemExtractorPanel.as",import.meta.url),"utf8");
const part = AS.slice(AS.indexOf("private function stopFusion("),AS.indexOf("private function fitIconSlot("))
  .replaceAll("private function ","function ")
  .replace(/:(?:Boolean|String|int|uint|Sprite|Shape|Graphics|Event|Object|void|\*)/g,"")
  .replace(/\s+as Sprite/g,"").replace(/\bis Function/g,"IS_FUNCTION");
const bodies=part.replace("!(BGSCodeObj.VisibleFusionIcon IS_FUNCTION)","typeof BGSCodeObj.VisibleFusionIcon !== 'function'");
const shapeLog=[];
class Shape {constructor(){this.graphics={lineTo:()=>{},moveTo:()=>{},endFill:()=>{},beginFill:()=>{}}}}
class Layer {
  constructor(kids=[]){this.kids=kids} get numChildren(){return this.kids.length} getChildAt(i){return this.kids[i]}
  removeChildAt(i){this.kids.splice(i,1)} addChild(kid){this.kids.push(kid)}
}
let serial=0, byRow={}, calls=[], answer="?", listeners=0;
function row(id){const k=++serial,holder=new Layer(["builtin"]);const r={holder,toString:()=>String(k),getChildByName:name=>name==="rowIcon"?holder:null};byRow[r]={fusionID:id,fusionDone:false};return r}
const valid="})~!!#!##!#"; // 1 density, four coordinates
const ctx={componentMetrics:byRow,fusionCache:{},fusionKeys:[],fusionChars:0,useFusionIcons:true,fusionOff:false,
  fusionScheduled:false,visible:true,page:"extract",rightRowsLayer:new Layer(),leftRowsLayer:new Layer(),
  BGSCodeObj:{VisibleFusionIcon:id=>{calls.push(id);return answer}},Event:{ENTER_FRAME:"enter"},
  addEventListener:()=>++listeners,removeEventListener:()=>--listeners,Shape,ITEM_ROW_HEIGHT:31,uint:x=>x>>>0,
  themeColor:()=>0xbadcfe,fitIconSlot:(art,x,y)=>{assert.deepEqual([x,y],[20,15.5])},setIconColor:(art,c)=>shapeLog.push(c)};
vm.createContext(ctx); vm.runInContext(bodies,ctx);
const frame=()=>ctx.onFusionFrame({});const set=(right,left=[])=>{ctx.rightRowsLayer=new Layer(right);ctx.leftRowsLayer=new Layer(left);ctx.scheduleFusion()};
const f1=row(100);const keepInput={focus:true,caret:7};ctx.searchField=keepInput;set([f1]);frame();assert.deepEqual(calls,[100]);assert.equal(f1.holder.kids[0],"builtin");
const r=row(0xfe000321),duplicate=row(0xfe000321),other=row(145);
set([r,other],[duplicate]);answer=valid;frame();assert.equal(calls.at(-1),0xfe000321);assert.equal(r.holder.kids[0] instanceof Shape,true);
assert.equal(duplicate.holder.kids[0] instanceof Shape,true);assert.equal(f1.holder.kids[0],"builtin");assert.equal(byRow[other].fusionDone,false);assert.equal(ctx.searchField,keepInput);
answer="";frame();assert.equal(other.holder.kids[0],"builtin");assert.equal(byRow[other].fusionDone,true);frame();assert.equal(listeners,0);
const n=calls.length;const repeat=row(145);set([repeat]);frame();assert.equal(calls.length,n);assert.equal(byRow[repeat].fusionDone,true);
ctx.page="nav";set([row(8)]);frame();ctx.page="extract";ctx.visible=false;frame();ctx.visible=true;ctx.useFusionIcons=false;frame();assert.equal(calls.length,n);
ctx.useFusionIcons=true;const bad=row(555);answer="malformed";set([bad]);frame();assert.equal(bad.holder.kids[0],"builtin");assert.equal(byRow[bad].fusionDone,true);
const absent=row(123);answer="!";set([absent]);frame();assert.equal(absent.holder.kids[0],"builtin");assert.equal(ctx.fusionOff,true);assert.equal(listeners,0);
ctx.fusionOff=false;ctx.BGSCodeObj={};set([row(15)]);frame();assert.equal(ctx.fusionOff,true);assert.equal(listeners,0);
for(let i=0;i<2000;i++)ctx.rememberFusion(9000+i,"t".repeat(i%5===0?19000:2));
assert.ok(ctx.fusionKeys.length<=192);assert.ok(ctx.fusionChars<=524288);
assert.equal(new Set(ctx.fusionKeys).size,ctx.fusionKeys.length);assert.equal(Object.values(ctx.fusionCache).reduce((a,v)=>a+v.length,0),ctx.fusionChars);
const broken=new Layer(["fallback"]);assert.equal(ctx.drawFusion(broken,"}9~abc"),false);assert.deepEqual(broken.kids,["fallback"]);
assert.ok(shapeLog.every(c=>c===0xbadcfe));assert.equal(shapeLog.length,2);
console.log("PASS: real viewport method bodies, current visible IDs only, duplicate panes, no cross-row updates/rebuild, focus identity, absent/missing/malformed/built-in, navigation, positive and negative cache and memory cap.");
