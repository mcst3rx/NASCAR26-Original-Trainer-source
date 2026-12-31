// Build-time conversion only. No image framework is linked into the application.
const fs=require('fs'), path=require('path'), crypto=require('crypto');
const sharp=require(process.env.MCST3RX_SHARP || 'C:/Users/chevy/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/sharp');
const root=path.resolve(__dirname,'../..');
const kit=path.join(root,'build/Design References/MCST3RX-Race-Control-UI-Kit');
const reference=path.join(kit,'reference/race-control-theme-final-game-neutral.png');
const cleanHeader=path.join(root,'assets/branding/theme-cleanup/racing-header-clean-grille.png');
const output=path.join(__dirname,'resources/generated');fs.mkdirSync(output,{recursive:true});
const records=[];
async function save(name,id,input,width,height,fade=false){
 const {data}=await input.resize(width,height,{fit:'fill',kernel:'lanczos3'}).ensureAlpha().raw().toBuffer({resolveWithObject:true});
 for(let y=0;y<height;y++)for(let x=0;x<width;x++){
  const i=(y*width+x)*4;
  if(fade)data[i+3]=Math.round(255*Math.min(1,x/(width*.14),(width-1-x)/(width*.1)));
  const a=data[i+3]/255,r=data[i];data[i]=Math.round(data[i+2]*a);data[i+1]=Math.round(data[i+1]*a);data[i+2]=Math.round(r*a);
 }
 const header=Buffer.alloc(8);header.writeUInt32LE(width);header.writeUInt32LE(height,4);
 fs.writeFileSync(path.join(output,name+'.bgra'),Buffer.concat([header,data]));
 records.push({name,id,width,height,sha256:crypto.createHash('sha256').update(Buffer.concat([header,data])).digest('hex')});
}
(async()=>{
 // Supplied racing-header.webp has NASCAR 25 lettering. Use only approved
 // game-neutral reference regions; do not embed the historical artwork.
 await save('RacingHeader',9101,sharp(cleanHeader),1140,224,true);
 await save('HeaderLogo',9102,sharp(reference).extract({left:43,top:60,width:551,height:91}),780,129);
 await save('FooterLogo',9103,sharp(reference).extract({left:30,top:905,width:204,height:40}),260,51);
 const html=fs.readFileSync(path.join(kit,'renderer/index.html'),'utf8');
 for(const [i,name] of ['trophy','wrench','wheel','timer','users'].entries()){
  const match=html.match(new RegExp('<symbol id="i-'+name+'"[^>]*>([\\s\\S]*?)</symbol>'));if(!match)throw Error(name);
  const svg='<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="#83ddff" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">'+match[1]+'</svg>';
  await save('Section'+i,9104+i,sharp(Buffer.from(svg)),48,48);
 }
 fs.writeFileSync(path.join(output,'ThemeAssets.rc'),records.map(r=>r.id+' RCDATA "generated/'+r.name+'.bgra"').join('\n')+'\n');
 const sources=[reference,cleanHeader,path.join(kit,'renderer/index.html')].map(p=>({path:path.relative(root,p).replaceAll('\\','/'),sha256:crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex')}));
 fs.writeFileSync(path.join(output,'ASSETS.json'),JSON.stringify({sources,records,conversion:'Sharp build-time RGBA -> premultiplied BGRA, with width/height header; Lanczos3 resize. Artwork edges alpha-faded.',rejected_asset:'renderer/assets/artwork/racing-header.webp contains NASCAR 25 text; not embedded.',crops:{RacingHeader:[0,0,761,151],HeaderLogo:[43,60,551,91],FooterLogo:[30,905,204,40]}},null,2));
 console.log('Native theme assets generated: '+records.length);
})().catch(e=>{console.error(e);process.exit(1)});
