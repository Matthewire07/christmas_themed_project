const pptxgen = require('pptxgenjs');
const React = require('react'); const RDS = require('react-dom/server'); const sharp = require('sharp');
const fa = require('react-icons/fa');
const { applyTheme } = require(process.env.SKILL + '/scripts/apply_theme.js');

const THEME = { name: 'Naughty or Nice', headFontFace: 'Bookman Old Style', bodyFontFace: 'Calibri',
  colors: { dk1: '1A1A1A', lt1: 'FFFFFF', dk2: '0F2A1D', lt2: 'F3F6F2', accent1: 'C8102E', accent2: '1B7F3B',
            accent3: 'F4C542', accent4: '2B6CB0', accent5: '6A3FB5', accent6: 'EE7A12', hlink: 'C8102E', folHlink: '6A3FB5' } };
const HEX = THEME.colors;

async function icon(Comp, color) {
  const svg = RDS.renderToStaticMarkup(React.createElement(Comp, { color: '#' + color, size: 256 }));
  const buf = await sharp(Buffer.from(svg)).resize(256, 256).png().toBuffer();
  return 'image/png;base64,' + buf.toString('base64');
}

const SMILE = ['000000000000','000110011000','000110011000','000000000000','001000000100','000100001000','000011110000','000000000000'];
const ANGRY = ['001000000100','000100001000','000110011000','000000000000','000000000000','000011110000','000100001000','001000000100'];
const TREE  = ['000001100000','000001100000','000011110000','000111111000','000011110000','001111111100','011111111110','000001100000'];

(async () => {
  const pres = new pptxgen();
  pres.layout = 'LAYOUT_WIDE';
  pres.author = 'Matthew and Misha'; pres.title = "Santa's Naughty or Nice Choir";
  pres.theme = { headFontFace: THEME.headFontFace, bodyFontFace: THEME.bodyFontFace };
  const C = pres.SchemeColor;

  pres.defineSlideMaster({ title: 'DARK_TITLE', background: { color: C.text2 },
    objects: [
      { placeholder: { options: { name: 'title', type: 'title', x: 0.6, y: 0.9, w: 6.6, h: 2.6, fontSize: 44, bold: true, color: C.background1, valign: 'bottom', align: 'left', margin: 0 }, text: '' } },
      { placeholder: { options: { name: 'body', type: 'body', x: 0.6, y: 3.65, w: 6.4, h: 1.2, fontSize: 18, color: C.background2, valign: 'top', margin: 0 }, text: '' } },
    ] });
  pres.defineSlideMaster({ title: 'LIGHT_CONTENT', background: { color: C.background1 },
    objects: [
      { placeholder: { options: { name: 'title', type: 'title', x: 0.6, y: 0.4, w: 12.1, h: 0.85, fontSize: 36, bold: true, color: C.text2, valign: 'middle', align: 'left', margin: 0 }, text: '' } },
    ], slideNumber: { x: 12.4, y: 7.0, w: 0.5, h: 0.3, fontSize: 10, color: '7A7A7A' } });

  // LED grid motif: 12x8 dots, lit = gold
  function grid(slide, pattern, x, y, cell, onColor, offColor, name) {
    for (let r = 0; r < 8; r++) for (let c = 0; c < 12; c++) {
      const on = pattern[r][c] === '1';
      slide.addShape(pres.shapes.OVAL, { x: x + c * cell, y: y + r * cell, w: cell * 0.72, h: cell * 0.72,
        fill: { color: on ? onColor : offColor }, line: { type: 'none' }, objectName: `${name}-${r}-${c}` });
    }
  }

  // ---------- Slide 1: title ----------
  pres.addSection({ title: 'Intro' });
  let s = pres.addSlide({ masterName: 'DARK_TITLE', sectionTitle: 'Intro' });
  s.addText("Santa's Naughty or Nice Choir", { placeholder: 'title' });
  s.addText('Step in front of the camera. Claude decides if you are NICE or NAUGHTY, an Arduino stage shows the verdict, and you join the choir.', { placeholder: 'body' });
  s.addText([{ text: 'Team Naughty or Nice', options: { bold: true, color: C.accent3, breakLine: true } },
             { text: 'Matthew & Misha', options: { color: C.background1 } }],
    { x: 0.6, y: 5.35, w: 5.5, h: 0.9, fontSize: 20, margin: 0, isTextBox: true, objectName: 'team' });
  s.addText('CBC Hardware Build Day', { x: 0.6, y: 6.45, w: 5.5, h: 0.4, fontSize: 12, color: 'B9C9BE', margin: 0, isTextBox: true, objectName: 'event' });
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 7.45, y: 1.45, w: 5.4, h: 3.4, rectRadius: 0.12, fill: { color: C.accent3 }, line: { type: 'none' }, objectName: 'shotFrame' });
  s.addImage({ path: 'demo.png', x: 7.55, y: 1.55, w: 5.2, h: 3.2, sizing: { type: 'cover', w: 5.2, h: 3.2 }, altText: 'The choir page: three masked faces judged NICE or NAUGHTY, singing Jingle Bells', objectName: 'demoShot' });
  s.addText('The camera page: masks, names, verdicts and the choir', { x: 7.45, y: 4.95, w: 5.4, h: 0.35, fontSize: 12, italic: true, color: 'B9C9BE', margin: 0, isTextBox: true, objectName: 'shotCaption' });
  grid(s, SMILE, 7.55, 5.6, 0.15, HEX.accent3, '27493A', 'smile');
  grid(s, ANGRY, 9.75, 5.6, 0.15, HEX.accent1, '27493A', 'angry');
  grid(s, TREE, 11.95, 5.6, 0.075 * 1.0, HEX.accent2, '27493A', 'treeSmall');
  s.addNotes('Hi, we are Team Naughty or Nice: Matthew and Misha. Our project is Santa\'s Naughty or Nice Choir. A laptop webcam spots you, Claude judges you nice or naughty, our Arduino stage shows the verdict with Santa\'s arm and the LED grid, and then you get a Christmas mask and a part in a singing choir.');

  // ---------- Slide 2: how it works ----------
  pres.addSection({ title: 'How it works' });
  s = pres.addSlide({ masterName: 'LIGHT_CONTENT', sectionTitle: 'How it works' });
  s.addText('How it works', { placeholder: 'title' });
  const steps = [
    [fa.FaVideo, HEX.accent4, 'Webcam page', 'Finds each new face, gives it a mask and a name, and adds it to the choir'],
    [fa.FaLaptopCode, HEX.accent2, 'The bridge', 'Runs on the laptop: tells the board to scan, then asks Claude for a verdict'],
    [fa.FaMagic, HEX.accent5, 'Claude decides', 'NICE or NAUGHTY, a silly name like "Lady Tinsel", and a four-word line'],
    [fa.FaMicrochip, HEX.accent1, 'Arduino stage', 'Arm points at the card, the LED grid shows a face and scrolls the line'],
  ];
  const cw = 2.75, gap = 0.37, y0 = 1.6;
  for (let i = 0; i < steps.length; i++) {
    const [Ic, col, head, body] = steps[i];
    const x = 0.6 + i * (cw + gap);
    s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y: y0, w: cw, h: 2.75, rectRadius: 0.1, fill: { color: C.background2 }, line: { type: 'none' }, objectName: `card${i}` });
    s.addShape(pres.shapes.OVAL, { x: x + 0.25, y: y0 + 0.25, w: 0.75, h: 0.75, fill: { color: col }, line: { type: 'none' }, objectName: `iconCircle${i}` });
    s.addImage({ data: await icon(Ic, 'FFFFFF'), x: x + 0.43, y: y0 + 0.43, w: 0.39, h: 0.39, altText: head, objectName: `icon${i}` });
    s.addText(`${i + 1}. ${head}`, { x: x + 0.25, y: y0 + 1.1, w: cw - 0.4, h: 0.45, fontSize: 18, bold: true, color: C.text2, margin: 0, isTextBox: true, objectName: `head${i}` });
    s.addText(body, { x: x + 0.25, y: y0 + 1.55, w: cw - 0.45, h: 1.1, fontSize: 14, color: '3A3A3A', margin: 0, valign: 'top', isTextBox: true, objectName: `body${i}` });
    if (i < steps.length - 1) s.addText('→', { x: x + cw - 0.02, y: y0 + 1.0, w: gap + 0.04, h: 0.5, fontSize: 24, bold: true, color: C.accent1, align: 'center', margin: 0, isTextBox: true, objectName: `arrow${i}` });
  }
  // safety strip of three facts
  const facts = [
    ['8 s', 'between Claude calls: people who arrive in between get an instant random verdict'],
    ['20', 'Claude calls at most per 10 minutes, then backup lines like "Ho ho hold on!"'],
    ['0', 'internet needed on the board: only the laptop talks to Claude'],
  ];
  for (let i = 0; i < facts.length; i++) {
    const x = 0.6 + i * 4.1;
    s.addText(facts[i][0], { x, y: 4.85, w: 1.3, h: 0.9, fontSize: 44, bold: true, color: C.accent1, margin: 0, valign: 'middle', isTextBox: true, objectName: `stat${i}` });
    s.addText(facts[i][1], { x: x + 1.35, y: 4.85, w: 2.55, h: 0.9, fontSize: 13, color: '3A3A3A', margin: 0, valign: 'middle', isTextBox: true, objectName: `statLabel${i}` });
  }
  s.addText('Every NICE or NAUGHTY person sings a part: nice voices in tune, naughty ones gruff and wobbly.', { x: 0.6, y: 6.2, w: 11.6, h: 0.45, fontSize: 15, italic: true, color: C.accent2, margin: 0, isTextBox: true, objectName: 'choirLine' });
  s.addNotes('The laptop runs two things. The webcam page finds faces and gives each one a mask, a name and a choir part. The bridge connects that page, Claude and the Arduino. When someone arrives the bridge tells the board to scan, asks Claude for a verdict, then sends the verdict to the board. To protect our Claude usage there is an 8 second cooldown and a cap of 20 calls per 10 minutes, with backup lines when Claude is busy.');

  // ---------- Slide 3: the stage ----------
  pres.addSection({ title: 'The stage' });
  s = pres.addSlide({ masterName: 'LIGHT_CONTENT', sectionTitle: 'The stage' });
  s.addText('The stage: an Arduino UNO R4 WiFi', { placeholder: 'title' });
  s.addImage({ path: 'wiring.png', x: 0.6, y: 1.4, w: 6.35, h: 5.4, altText: 'Full wiring diagram of the stage', objectName: 'wiring' });
  const parts = [
    [fa.FaHandPointRight, HEX.accent6, "Santa's arm (servo)", 'Swings while scanning, then points at NICE (right) or NAUGHTY (left)'],
    [fa.FaTh, HEX.accent3, 'Built-in LED grid', 'Scan bar, then a smiley or angry face, and Claude\'s line scrolling past'],
    [fa.FaLightbulb, HEX.accent2, 'Lights', 'Two-colour LED flashes while Santa thinks and twinkles when idle; a 7-colour LED for sparkle'],
    [fa.FaMicrophone, HEX.accent4, 'Big sound sensor', 'Hears the room cheer, and Claude eggs the choir on: "LOUDER, ELVES!"'],
  ];
  for (let i = 0; i < parts.length; i++) {
    const [Ic, col, head, body] = parts[i];
    const y = 1.45 + i * 1.32;
    s.addShape(pres.shapes.OVAL, { x: 7.35, y, w: 0.7, h: 0.7, fill: { color: col }, line: { type: 'none' }, objectName: `pIconCircle${i}` });
    s.addImage({ data: await icon(Ic, 'FFFFFF'), x: 7.52, y: y + 0.17, w: 0.36, h: 0.36, altText: head, objectName: `pIcon${i}` });
    s.addText(head, { x: 8.25, y: y - 0.02, w: 4.5, h: 0.4, fontSize: 18, bold: true, color: C.text2, margin: 0, isTextBox: true, objectName: `pHead${i}` });
    s.addText(body, { x: 8.25, y: y + 0.38, w: 4.5, h: 0.75, fontSize: 14, color: '3A3A3A', margin: 0, valign: 'top', isTextBox: true, objectName: `pBody${i}` });
  }
  s.addNotes('This is our stage. Santa\'s cardboard arm is on a 9 gram servo: it swings while Santa thinks, then points at the NICE or NAUGHTY card. The R4\'s built-in LED grid shows a scan bar, then a smiley or angry face, and scrolls Claude\'s line. The two-colour LED flashes during the scan and twinkles when nobody is there, and the sound sensor hears the room cheer. Every LED colour goes through a 1k resistor because the R4\'s pins only give 8 milliamps.');

  // ---------- Slide 4: closing ----------
  pres.addSection({ title: 'Try it' });
  s = pres.addSlide({ masterName: 'DARK_TITLE', sectionTitle: 'Try it' });
  s.addText('Come and get judged', { placeholder: 'title' });
  s.addText('Step in front of the camera, find out if you are NICE or NAUGHTY, and sing your part.', { placeholder: 'body' });
  const what = [['NICE', HEX.accent2, SMILE, 'Santa, reindeer or snowman mask, arm points right, smiley face, sings in tune'],
                ['NAUGHTY', HEX.accent1, ANGRY, 'Devil elf, coal or grump mask, arm points left, angry face, sings off-key']];
  for (let i = 0; i < 2; i++) {
    const [lab, col, pat, txt] = what[i];
    const y = 1.6 + i * 2.25;
    s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 7.45, y, w: 5.3, h: 1.95, rectRadius: 0.1, fill: { color: '1C3B2C' }, line: { type: 'none' }, objectName: `vCard${i}` });
    grid(s, pat, 7.7, y + 0.35, 0.13, col === HEX.accent2 ? HEX.accent3 : HEX.accent1, '2F5242', `vGrid${i}`);
    s.addText(lab, { x: 9.45, y: y + 0.25, w: 3.1, h: 0.5, fontSize: 24, bold: true, color: col === HEX.accent2 ? '6EE58F' : 'FF7A8A', margin: 0, isTextBox: true, objectName: `vLab${i}` });
    s.addText(txt, { x: 9.45, y: y + 0.8, w: 3.1, h: 1.0, fontSize: 14, color: C.background2, margin: 0, valign: 'top', isTextBox: true, objectName: `vTxt${i}` });
  }
  s.addText([{ text: 'Thank you!', options: { bold: true, color: C.accent3, breakLine: true } },
             { text: 'Team Naughty or Nice: Matthew & Misha', options: { color: C.background1 } }],
    { x: 0.6, y: 5.35, w: 6.4, h: 0.9, fontSize: 20, margin: 0, isTextBox: true, objectName: 'thanks' });
  s.addNotes('That is our project. Come and stand in front of the camera: if you are nice you get a nice mask, Santa points at NICE and you sing in tune; if you are naughty, you get the devil elf and sing off-key. Thank you!');

  await pres.writeFile({ fileName: process.argv[2] });
  await applyTheme(process.argv[2], THEME);
  console.log('ok');
})();
