const fs = require('fs');
const path = require('path');

// === Change this filename as needed ===
const inputFile = 'test4.hex';  // your MARS hex file

const outputFile = path.basename(inputFile, path.extname(inputFile)) + '_logisim.hex';

// === Read input ===
let data = fs.readFileSync(inputFile, 'utf8')
  .split(/\r?\n/)
  .filter(line => line.trim() !== ''); // remove empty lines

// === Build new content ===
let output = [];
output.push('v2.0 raw'); // header line

for (const line of data) {
  output.push(line.trim());      // instruction line
  output.push('00000000');       // padding line 1
  output.push('00000000');       // padding line 2
  output.push('00000000');       // padding line 3
}

// === Write output ===
fs.writeFileSync(outputFile, output.join('\n'), 'utf8');
console.log(`Converted file saved as: ${outputFile}`);