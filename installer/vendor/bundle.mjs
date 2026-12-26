import {build} from 'esbuild';
await build({entryPoints:['entry.js'],bundle:true,minify:true,format:'iife',globalName:'esptool',outfile:'esptool-s3.js',legalComments:'inline',charset:'ascii',
 plugins:[{name:'s3only',setup(b){b.onLoad({filter:/esp-flasher-stub.*\.json$/},a=>/esp32s3\.json$/.test(a.path)?undefined:{contents:'{}',loader:'json'})}}]});
