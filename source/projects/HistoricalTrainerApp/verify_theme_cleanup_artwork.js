const fs=require('fs'),path=require('path'),assert=require('assert');
const sharp=require(process.env.MCST3RX_SHARP||'C:/Users/chevy/.cache/codex-runtimes/codex-primary-runtime/dependencies/node/node_modules/sharp');
const root=path.resolve(__dirname,'../..');
(async()=>{
 const original=await sharp(path.join(root,'build/Design References/MCST3RX-Race-Control-UI-Kit/reference/race-control-theme-final-game-neutral.png')).extract({left:606,top:42,width:761,height:151}).removeAlpha().raw().toBuffer();
 const clean=sharp(path.join(root,'assets/branding/theme-cleanup/racing-header-clean-grille.png'));
 const info=await clean.metadata();assert.equal(info.width,761);assert.equal(info.height,151);
 const actual=await clean.removeAlpha().raw().toBuffer();let changed=0,bounds=[761,151,0,0];
 for(let y=0;y<151;y++)for(let x=0;x<761;x++){
  const i=(y*761+x)*3;if(original[i]===actual[i]&&original[i+1]===actual[i+1]&&original[i+2]===actual[i+2])continue;
  assert(x>=195&&x<=352&&y>=86&&y<=113,'Pixel outside approved grille region changed');changed++;
  bounds=[Math.min(bounds[0],x),Math.min(bounds[1],y),Math.max(bounds[2],x),Math.max(bounds[3],y)];
 }
 assert.equal(changed,3169);assert.deepEqual(bounds,[195,86,352,113]);
 const report={result:'PASS',changed_pixels:changed,total_pixels:761*151,changed_bounds_inclusive:bounds,outside_grille_pixel_identical:true,source_size:[761,151]};
 if(process.argv[2])fs.writeFileSync(process.argv[2],JSON.stringify(report,null,2));console.log(JSON.stringify(report));
})().catch(e=>{console.error(e);process.exit(1)});
