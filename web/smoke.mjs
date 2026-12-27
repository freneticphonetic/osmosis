import V86 from "../_site/emulator/libv86.mjs";
import {readFileSync,writeFileSync} from "node:fs";
function image(p){const b=readFileSync("_site/"+p);return {buffer:b.buffer.slice(b.byteOffset,b.byteOffset+b.byteLength)};}
let output="", stage=0, vm;
try {
  vm=new V86({wasm_path:"_site/emulator/v86.wasm",memory_size:128*1024*1024,bios:image("emulator/seabios.bin"),vga_bios:image("emulator/vgabios.bin"),multiboot:image("boot.elf"),autostart:false,disable_keyboard:true,disable_mouse:true});
  await new Promise((resolve,reject)=>{
    const timer=setTimeout(()=>reject(new Error("Guest serial smoke test timed out")),120000);
    vm.add_listener("serial0-output-byte",b=>{
      output+=String.fromCharCode(b);
      if(!stage&&output.includes("OS/mosis native userspace shell")&&output.endsWith("osmosis> ")){stage=1;vm.serial0_send("echo browser-smoke-test\n");}
      else if(stage===1&&output.includes("\r\nbrowser-smoke-test\r\n")&&output.endsWith("osmosis> ")){stage=2;vm.serial0_send("selftest\n");}
      else if(stage===2&&output.includes("seek and timer ABI PASS")&&output.includes("SELFTEST PASS")&&output.endsWith("osmosis> ")){stage=3;vm.serial0_send("posixprobe alpha beta\n");}
      else if(stage===3&&output.includes("\r\nPOSIX subset PASS\r\n")&&output.endsWith("osmosis> ")){stage=4;vm.serial0_send("cd /init\n");}
      else if(stage===4&&output.endsWith("osmosis> ")){stage=5;vm.serial0_send("head hello.txt\n");}
      else if(stage===5&&output.includes("\r\nhello from initramfs\r\n")&&output.endsWith("osmosis> ")){stage=6;clearTimeout(timer);resolve();}
    });
    vm.add_listener("emulator-ready",()=>vm.run());
  });
  console.log("PASS: native guest boot, independent echo utility and full selftest in WASM");
} finally {
  writeFileSync("browser-boot.log",output);
  if(vm)await vm.destroy();
}
