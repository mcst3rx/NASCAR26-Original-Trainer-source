// Build-time rasterization only. No renderer is shipped with the application.
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const sharp=require(process.env.BRANDING_SHARP || 'C:/Users/chevy/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/sharp');
const root=path.resolve(__dirname,'../..'), input=path.join(root,'assets/branding'),output=path.join(__dirname,'ui/branding');fs.mkdirSync(output,{recursive:true});
(async()=>{
 let header='#pragma once\n#include <array>\n#include <cstdint>\nnamespace app::branding {\ninline constexpr unsigned IconSize=64;\n';const records=[];
 for(const [name,file] of [['YouTube','connect-youtube.png'],['Kofi','connect-kofi.svg'],['Discord','connect-discord.svg'],['GitHub','connect-github.svg']]){
 const raw=fs.readFileSync(path.join(input,file));
 const pipeline=sharp(raw,{density:192}).resize(64,64,{fit:'contain',background:{r:0,g:0,b:0,alpha:0}}).ensureAlpha();
 const png=await pipeline.clone().png().toBuffer();fs.writeFileSync(path.join(output,name+'.png'),png);
 const {data,info}=await pipeline.raw().toBuffer({resolveWithObject:true});if(info.channels!==4)throw Error('RGBA required');
 const bgra=Buffer.alloc(data.length);for(let i=0;i<data.length;i+=4){const a=data[i+3];bgra[i]=Math.round(data[i+2]*a/255);bgra[i+1]=Math.round(data[i+1]*a/255);bgra[i+2]=Math.round(data[i]*a/255);bgra[i+3]=a;}
 header+='inline constexpr std::array<std::uint8_t,16384> '+name+'={{\n';for(let i=0;i<bgra.length;i+=64)header+=Array.from(bgra.subarray(i,i+64)).join(',')+',\n';header+='}};\n';
 records.push({source:'assets/branding/'+file,sha256:crypto.createHash('sha256').update(raw).digest('hex'),generated:name+'.png',size:64,premultiplied_bgra_sha256:crypto.createHash('sha256').update(bgra).digest('hex')});
 }
 header+='}\n';fs.writeFileSync(path.join(output,'CommunityPixels.h'),header);fs.writeFileSync(path.join(output,'ASSETS.json'),JSON.stringify({renderer:'sharp '+sharp.versions.sharp,assets:records},null,2)+'\n');
})();
