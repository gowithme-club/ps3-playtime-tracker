// Draws ICON0.PNG, the icon of our program in the XMB: the gamepad mark over the words
// "playtime tracker" on a dark tile.
//
//   node installer/tools/icon0.js <server repository> <directory with Inter> <ICON0.PNG>
//
// The canvas is 320×176, but the XMB puts the title at a fixed offset from the canvas, about
// 277 px from its left edge, and centres the canvas in the column. So the artwork is a 176×176
// square in the middle with transparent margins: anything wider slides under the title.
const fs = require('fs');
const path = require('path');

const [server, fonts, out] = process.argv.slice(2);
if (!server || !fonts || !out) {
  console.error('node icon0.js <server> <fonts> <ICON0.PNG>');
  process.exit(2);
}
const NM = path.resolve(server, 'brand/node_modules');
const { Resvg } = require(path.join(NM, '@resvg/resvg-js'));
const sharp = require(path.join(NM, 'sharp'));

const MARK = fs.readFileSync(path.join(server, 'src/public/brand/w-gamepad.svg'), 'utf8').match(/ d="([^"]+)"/)[1];
const MARK_W = 321.541, MARK_H = 200;

const W = 320, H = 176, TILE = 176, X0 = (W - TILE) / 2;
const BG = '#131c16', ACID = '#c7f547', TEXT = '#f2f3f4';
const PAD = { w: 100, y: 18 };
const WORDS = { size: 35, first: 123, second: 157 };

const scale = PAD.w / MARK_W;
const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">
  <rect x="${X0}" width="${TILE}" height="${TILE}" rx="24" fill="${BG}"/>
  <path d="${MARK}" fill="${ACID}" fill-rule="evenodd" transform="translate(${W / 2 - PAD.w / 2} ${PAD.y}) scale(${scale})"/>
  <g font-family="Inter" font-weight="600" font-size="${WORDS.size}" text-anchor="middle" letter-spacing="-0.5">
    <text x="${W / 2}" y="${WORDS.first}" fill="${ACID}">playtime</text>
    <text x="${W / 2}" y="${WORDS.second}" fill="${TEXT}">tracker</text>
  </g></svg>`;

(async () => {
  const png = new Resvg(svg, {
    font: { fontFiles: [path.join(fonts, 'Inter-SemiBold.ttf')], loadSystemFonts: false, defaultFontFamily: 'Inter' },
  }).render().asPng();
  const buf = await sharp(png).png({ compressionLevel: 9, progressive: false }).toBuffer();
  fs.writeFileSync(out, buf);
  console.log(out, buf.length, 'bytes', `mark ${Math.round(MARK_H * scale)} px high`);
})();
