// postbuild-assets.js
// This script updates gbp_web_assets.h with built HTML, JS, and CSS assets.

import fs from 'fs';
import path from 'path';
import { fileURLToPath } from 'url';

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);

const DIST_DIR = path.join(__dirname, 'dist');
const HEADER_PATH = path.join(__dirname, '../include/gbp_web_assets.h');

function escapeRawLiteral(content) {
  // Escape only the sequence )rawliteral"
  return content.replace(/\)rawliteral"/g, ')rawlitera\"');
}

function makeAssetConst(name, content) {
  return `const char ${name}[] PROGMEM = R"rawliteral(\n${content}\n)rawliteral";\n`;
}

function main() {
  const html = fs.readFileSync(path.join(DIST_DIR, 'index.html'), 'utf8');
  const js = fs.readFileSync(path.join(DIST_DIR, 'index.js'), 'utf8');
  const css = fs.readFileSync(path.join(DIST_DIR, 'index.css'), 'utf8');
  const icon = fs.readFileSync(path.join(DIST_DIR, 'icon.svg'), 'utf8');

  const headerContent = `#include <pgmspace.h>\n\n${makeAssetConst('GBP_HTML', escapeRawLiteral(html))}\n\n${makeAssetConst('GBP_JS', escapeRawLiteral(js))}\n\n${makeAssetConst('GBP_CSS', escapeRawLiteral(css))}\n\n${makeAssetConst('GBP_ICON', escapeRawLiteral(icon))}\n`;

  fs.writeFileSync(HEADER_PATH, headerContent, 'utf8');
  console.log('gbp_web_assets.h recreated with latest assets.');
}

main();
