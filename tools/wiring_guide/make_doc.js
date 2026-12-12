const fs = require('fs');
const path = require('path');
const {
  Document, Packer, Paragraph, TextRun, ImageRun, Table, TableRow, TableCell, WidthType,
  ShadingType, AlignmentType, HeadingLevel, LevelFormat, PageBreak, BorderStyle, Footer, PageNumber,
} = require('docx');

const DIR = __dirname;
const OUT = process.argv[2];
const FONT = 'Arial';
const CONTENT_W = 9746;            // A4 width 11906 minus 2 x 1080 margins
const IMG_W = 640, IMG_H = Math.round(640 * 1360 / 1600);

const img = (n) => new Paragraph({
  alignment: AlignmentType.CENTER, spacing: { before: 60, after: 120 },
  children: [new ImageRun({ type: 'png', data: fs.readFileSync(path.join(DIR, `step${n}.png`)),
    transformation: { width: IMG_W, height: IMG_H },
    altText: { title: `Wiring step ${n}`, description: `Wiring diagram for step ${n}`, name: `step${n}` } })],
});

const p = (text, opts = {}) => new Paragraph({
  spacing: { after: opts.after ?? 120 },
  children: (Array.isArray(text) ? text : [text]).map(t => typeof t === 'string' ? new TextRun(t) : t),
});
const b = (t) => new TextRun({ text: t, bold: true });
const bullet = (parts) => new Paragraph({ numbering: { reference: 'bullets', level: 0 }, spacing: { after: 60 },
  children: (Array.isArray(parts) ? parts : [parts]).map(t => typeof t === 'string' ? new TextRun(t) : t) });
const check = (parts) => new Paragraph({ numbering: { reference: 'checks', level: 0 }, spacing: { after: 60 },
  children: (Array.isArray(parts) ? parts : [parts]).map(t => typeof t === 'string' ? new TextRun(t) : t) });
const h1 = (t) => new Paragraph({ heading: HeadingLevel.HEADING_1, children: [new TextRun(t)] });
const h2 = (t) => new Paragraph({ heading: HeadingLevel.HEADING_2, children: [new TextRun(t)] });
const pageBreak = () => new Paragraph({ children: [new PageBreak()] });

const border = { style: BorderStyle.SINGLE, size: 4, color: 'BBBBBB' };
const borders = { top: border, bottom: border, left: border, right: border };
function table(headers, rows, widths) {
  const cell = (t, i, head) => new TableCell({
    width: { size: widths[i], type: WidthType.DXA }, borders,
    shading: head ? { type: ShadingType.CLEAR, fill: '1B5E20', color: 'auto' } : undefined,
    margins: { top: 60, bottom: 60, left: 100, right: 100 },
    children: [new Paragraph({ children: [new TextRun({ text: t, bold: head, color: head ? 'FFFFFF' : undefined })] })],
  });
  return new Table({
    width: { size: widths.reduce((a, c) => a + c, 0), type: WidthType.DXA }, columnWidths: widths,
    rows: [new TableRow({ tableHeader: true, children: headers.map((t, i) => cell(t, i, true)) }),
           ...rows.map(r => new TableRow({ cantSplit: true, children: r.map((t, i) => cell(t, i, false)) }))],
  });
}
const WIRE_W = [3000, 3373, 3373];
const wires = (rows) => table(['Wire', 'From', 'To'], rows, WIRE_W);
const gap = () => new Paragraph({ spacing: { after: 60 }, children: [] });

const steps = [
  { n: 1, title: 'Step 1: Power rails',
    intro: 'Give the breadboard power. Every part takes its 5V and GND from the two long rails, so this comes first.',
    rows: [['Red jumper', 'Board pin 5V', 'Breadboard + rail (red line)'],
           ['Black jumper', 'Board pin GND (any of them)', 'Breadboard - rail (blue or black line)']],
    tips: [[b('Rails: '), 'the long rows down the side are joined all the way along. Some breadboards split them halfway: if a part far down gets no power, bridge the gap with a short wire (the multimeter on its beep setting shows whether two holes are joined).'],
           [b('Don\'t mix up 5V and 3.3V: '), 'the board has both. Use the one labelled 5V.']],
    check: 'Red wire from 5V to the + rail, black wire from GND to the - rail.' },
  { n: 2, title: 'Step 2: The servo (Santa\'s arm)',
    intro: 'The servo moves Santa\'s cardboard arm to point at the NICE or NAUGHTY card.',
    rows: [['Orange (signal)', 'Servo orange', 'Board pin D9'],
           ['Red (power)', 'Servo red', 'Breadboard + rail'],
           ['Brown (ground)', 'Servo brown', 'Breadboard - rail']],
    tips: [[b('Plugging in: '), 'the servo ends in a 3-hole socket. Push a male jumper into each hole.'],
           [b('Cardboard later: '), 'fit the small plastic arm now, but tape the cardboard on after the first test, once you have seen where 90 degrees (straight up) is.']],
    check: 'Orange to D9, red to +, brown to -.' },
  { n: 3, title: 'Step 3: The RGB LED',
    intro: 'The main verdict light: it flashes red and green while Santa decides, then shows green (NICE) or red (NAUGHTY).',
    rows: [['Red colour', 'Board pin D3', '1k resistor, then module pin R'],
           ['Green colour', 'Board pin D5', '1k resistor, then module pin G'],
           ['Blue colour', 'Board pin D6', '1k resistor, then module pin B'],
           ['Ground', 'Module pin - (or GND)', 'Breadboard - rail']],
    tips: [[b('How "through a resistor" works on a breadboard: '), 'push the resistor\'s two legs into two different rows. Jumper from the board pin into the row of one leg, and from the module pin into the row of the other leg. The resistor then sits in the middle of the wire.'],
           [b('Which resistor: '), '1k is brown-black-red (then a gold band). The multimeter on 2k or 20k should read about 1.0 kOhm.'],
           [b('Why 1k: '), 'the R4\'s pins only give 8 mA. Without the resistor the LED could damage the pin.']],
    check: 'Three resistors in place; R to D3, G to D5, B to D6; - to the - rail.' },
  { n: 4, title: 'Step 4: The two-colour LED',
    intro: 'A second light that flashes the opposite colour while Santa scans, shows the verdict, and twinkles red and green when nobody is there.',
    rows: [['Red colour', 'Board pin D10', '1k resistor, then module red pin'],
           ['Green colour', 'Board pin D11', '1k resistor, then module green pin'],
           ['Ground', 'Module pin -', 'Breadboard - rail']],
    tips: [[b('Labels vary: '), 'usually the middle pin is one colour and S is the other. Guess, and if red and green come out the wrong way round in the test, just swap the D10 and D11 wires.'],
           [b('Resistors again: '), 'one 1k on each colour wire, the same way as step 3.']],
    check: 'Two more resistors; colours to D10 and D11; - to the - rail.' },
  { n: 5, title: 'Step 5: The 7-colour flash LED',
    intro: 'Decoration: it cycles through colours by itself as soon as it has power. It needs no code and no board pin.',
    rows: [['Power', 'Module pin S', 'Breadboard + rail (NOT a board pin)'],
           ['Ground', 'Module pin -', 'Breadboard - rail']],
    tips: [[b('Third pin: '), 'if the middle pin is marked +, connect it to the + rail too.'],
           [b('No resistor: '), 'it has its own little chip inside.']],
    check: 'S to the + rail, - to the - rail.' },
  { n: 6, title: 'Step 6: The big sound sensor',
    intro: 'Hears the room cheer or sing up. The board then sends "EVENT loud" and Claude reacts on the LED grid.',
    rows: [['Sound signal', 'Sensor pin A0', 'Board pin A1 (analogue side of the board)'],
           ['Power', 'Sensor pin +', 'Breadboard + rail'],
           ['Ground', 'Sensor pin G', 'Breadboard - rail'],
           ['(nothing)', 'Sensor pin D0', 'Leave empty']],
    tips: [[b('A0 vs A1: '), 'A0 is the sensor\'s pin name; it goes to the board pin labelled A1.'],
           [b('Placement: '), 'keep it away from the laptop speakers, or it will hear the choir and keep cheering itself on.'],
           [b('Fires by itself? '), 'turn the screw on its blue box a little at a time until only a real cheer sets it off.']],
    check: 'A0 to board A1, + to +, G to -, D0 empty.' },
  { n: 7, title: 'Step 7: The button (optional)',
    intro: 'A test button: press it and Claude says something. Skip this step if you have no button module.',
    rows: [['Signal', 'Button pin S', 'Board pin D2'],
           ['Power', 'Button pin +', 'Breadboard + rail'],
           ['Ground', 'Button pin -', 'Breadboard - rail']],
    tips: [[b('Any button module works: '), 'the code learns at start-up whether "not pressed" reads high or low.']],
    check: 'S to D2, + to +, - to -.' },
];

const children = [];
// ---- Cover / intro ----
children.push(new Paragraph({ heading: HeadingLevel.TITLE, children: [new TextRun('Santa\'s Naughty or Nice Choir')] }));
children.push(new Paragraph({ spacing: { after: 240 }, children: [new TextRun({ text: 'Step-by-step wiring guide for the stage (Arduino UNO R4 WiFi)', size: 28, color: '555555' })] }));
children.push(p('This guide builds the stage one part at a time, from an empty breadboard to the full wiring diagram. Each step has a picture, a table of the exact wires, and a quick check before you move on.'));
children.push(h2('How to read the pictures'));
children.push(bullet([b('Coloured and glowing yellow: '), 'the wires to connect in this step (marked NEW).']));
children.push(bullet([b('Grey: '), 'wires you have already connected in earlier steps.']));
children.push(bullet([b('Dashed boxes: '), 'parts you will add later.']));
children.push(bullet([b('A dot on a rail: '), 'the wire plugs into that rail. Wires that cross without a dot are not connected.']));
children.push(h2('Golden rules'));
children.push(bullet([b('USB cable unplugged '), 'the whole time you are wiring. Plug it in only at the very end.']));
children.push(bullet([b('1k resistors (brown-black-red) '), 'go on the five LED colour wires only: three for the RGB LED and two for the two-colour LED. Nothing else needs one.']));
children.push(bullet([b('One part at a time. '), 'Finish the check at the end of each step before starting the next.']));
children.push(bullet([b('Keep Santa\'s arm light '), '(cardboard). A heavy or blocked servo can reset the board.']));
children.push(h2('What you need'));
children.push(table(['Part', 'How many', 'Notes'], [
  ['Arduino UNO R4 WiFi + USB-C cable', '1', 'A data cable, not a charge-only one'],
  ['Breadboard', '1', 'Its long side rails are the + and - rails'],
  ['Jumper wires', 'about 22', 'Male-male for the breadboard, male-female for module pins'],
  ['9g micro servo', '1', 'With its small plastic arm and screw'],
  ['RGB LED module', '1', 'Pins R, G, B, -'],
  ['Two-colour LED module (red/green)', '1', 'Three pins'],
  ['7-colour flash LED module', '1', 'Decoration, no code'],
  ['Big sound sensor module', '1', 'Blue box with a screw; pins A0, G, +, D0'],
  ['Button module', '1 (optional)', 'Pins S, +, -'],
  ['1k resistors', '5', 'Brown-black-red; check with the multimeter (about 1.0 kOhm)'],
  ['Multimeter', '1', 'Check resistors and whether two holes are joined'],
  ['Hardboard, cardboard, tape, pen', '-', 'Base, Santa\'s arm, NICE and NAUGHTY cards'],
], [3600, 1500, 4646]));
children.push(pageBreak());

// ---- Step 0 ----
children.push(h1('Before you start: what goes where'));
children.push(p('Lay the board and breadboard side by side. Nothing is connected yet. The dashed boxes show every part you will add, in order from top to bottom.'));
children.push(img(0));
children.push(p([b('Find the pins: '), 'the labels 5V, GND, D2, D3, D5, D6, D9, D10, D11 and A1 are printed next to the headers on the board. The digital pins (D) are along one edge, 5V, GND and the analogue pins (A) along the other.']));
children.push(pageBreak());

// ---- Steps 1-7 ----
for (const s of steps) {
  children.push(h1(s.title));
  children.push(p(s.intro));
  children.push(img(s.n));
  children.push(wires(s.rows));
  children.push(gap());
  for (const t of s.tips) children.push(bullet(t));
  children.push(check([b('Check before moving on: '), s.check]));
  children.push(pageBreak());
}

// ---- Done ----
children.push(h1('Done: the full stage wiring'));
children.push(p('Your wiring should now look exactly like this. It is the same as the team\'s wiring_diagram.png in the project folder.'));
children.push(img(8));
children.push(h2('Final check (USB still unplugged)'));
for (const t of [
  '5V to the + rail and GND to the - rail',
  'Servo: orange D9, red +, brown -',
  'RGB LED: R through 1k to D3, G through 1k to D5, B through 1k to D6, - to -',
  'Two-colour LED: red through 1k to D10, green through 1k to D11, - to -',
  '7-colour LED: S to +, - to - (no board pin)',
  'Sound sensor: A0 to A1, + to +, G to -, D0 empty',
  'Button (optional): S to D2, + to +, - to -',
  'No bare wire ends touching each other, and no resistor legs touching',
]) children.push(check(t));
children.push(pageBreak());
children.push(h1('Plug in and test'));
children.push(new Paragraph({ numbering: { reference: 'numbers', level: 0 }, spacing: { after: 80 }, children: [b('Plug in the USB-C cable. '), new TextRun('The 7-colour LED starts changing colour straight away (it is on 5V).')] }));
children.push(new Paragraph({ numbering: { reference: 'numbers', level: 0 }, spacing: { after: 80 }, children: [b('Upload the code. '), new TextRun('In a terminal in the workshop folder, type:')] }));
children.push(new Paragraph({ indent: { left: 720 }, spacing: { after: 60 }, children: [new TextRun({ text: 'python upload.py sketches/choir_stage', font: 'Consolas', size: 22 })] }));
children.push(new Paragraph({ indent: { left: 720 }, spacing: { after: 120 }, children: [new TextRun('On Windows type py instead of python; on a Mac, python3. Or ask Claude Code to upload sketches/choir_stage.')] }));
children.push(new Paragraph({ numbering: { reference: 'numbers', level: 0 }, spacing: { after: 80 }, children: [b('Watch the board: '), new TextRun('"HO HO HO" scrolls across the LED grid, then a Christmas tree appears. The servo moves to 90 degrees (straight up).')] }));
children.push(new Paragraph({ numbering: { reference: 'numbers', level: 0 }, spacing: { after: 80 }, children: [b('Test the whole show for free '), new TextRun('(no Claude usage):')] }));
children.push(new Paragraph({ indent: { left: 720 }, spacing: { after: 60 }, children: [new TextRun({ text: 'python bridge/bridge.py --choir --fake', font: 'Consolas', size: 22 })] }));
children.push(new Paragraph({ indent: { left: 720 }, spacing: { after: 120 }, children: [new TextRun('Open http://127.0.0.1:8000 in Chrome or Edge and click "Demo with pretend people". For each person: the scan bar sweeps, the arm swings, the LEDs flash, then a smiley or angry face and the arm points at a card.')] }));
children.push(new Paragraph({ numbering: { reference: 'numbers', level: 0 }, spacing: { after: 80 }, children: [b('Tape on the cardboard arm and cards: '), new TextRun('NICE to the right (about 155 degrees), NAUGHTY to the left (about 25 degrees).')] }));
children.push(new Paragraph({ numbering: { reference: 'numbers', level: 0 }, spacing: { after: 160 }, children: [b('The real thing: '), new TextRun('stop the test with Ctrl+C, run python bridge/bridge.py --choir, open http://127.0.0.1:8000, allow the camera and step into view.')] }));
children.push(h2('If something is wrong'));
children.push(table(['What you see', 'What to do'], [
  ['Nothing lights and the grid is dark', 'Check the USB cable is a data cable and the upload said it finished.'],
  ['One LED colour never lights', 'Follow that colour\'s wire: pin, resistor row, module pin. A resistor leg may be in the wrong row.'],
  ['Two-colour LED shows red when it should be green', 'Unplug USB, swap the D10 and D11 wires.'],
  ['Board resets when the arm moves', 'The arm is too heavy or hits something. Make it lighter and give it room.'],
  ['Sound sensor keeps firing by itself', 'Turn its screw down a little, and move it away from the speakers.'],
  ['Sound sensor not wired yet', 'Set SOUND_SENSOR_CONNECTED = false near the top of choir_stage.ino and upload again.'],
  ['Arm points at the wrong card', 'Move the cards, or tell Claude what it does so it can adjust the angles.'],
], [3800, 5946]));

const doc = new Document({
  creator: 'Naughty or Nice Choir team',
  title: 'Step-by-step wiring guide',
  styles: {
    default: { document: { run: { font: FONT, size: 22 } } },
    paragraphStyles: [
      { id: 'Title', name: 'Title', basedOn: 'Normal', next: 'Normal', quickFormat: true,
        run: { font: FONT, size: 52, bold: true, color: '1B5E20' }, paragraph: { spacing: { before: 0, after: 120 }, keepNext: true } },
      { id: 'Heading1', name: 'Heading 1', basedOn: 'Normal', next: 'Normal', quickFormat: true,
        run: { font: FONT, size: 34, bold: true, color: 'C8102E' }, paragraph: { spacing: { before: 0, after: 120 }, keepNext: true, outlineLevel: 0 } },
      { id: 'Heading2', name: 'Heading 2', basedOn: 'Normal', next: 'Normal', quickFormat: true,
        run: { font: FONT, size: 26, bold: true, color: '1B5E20' }, paragraph: { spacing: { before: 200, after: 80 }, keepNext: true, outlineLevel: 1 } },
    ],
  },
  numbering: { config: [
    { reference: 'bullets', levels: [{ level: 0, format: LevelFormat.BULLET, text: '•', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 720, hanging: 360 } } } }] },
    { reference: 'checks', levels: [{ level: 0, format: LevelFormat.BULLET, text: '☐', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 720, hanging: 360 } } } }] },
    { reference: 'numbers', levels: [{ level: 0, format: LevelFormat.DECIMAL, text: '%1.', alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 720, hanging: 360 } } } }] },
  ] },
  sections: [{
    properties: { page: { size: { width: 11906, height: 16838 }, margin: { top: 1080, bottom: 1080, left: 1080, right: 1080 } } },
    footers: { default: new Footer({ children: [new Paragraph({ alignment: AlignmentType.CENTER, children: [
      new TextRun({ text: 'Naughty or Nice Choir: wiring guide    page ', size: 18, color: '888888' }),
      new TextRun({ children: [PageNumber.CURRENT], size: 18, color: '888888' })] })] }) },
    children,
  }],
});
Packer.toBuffer(doc).then(buf => { fs.writeFileSync(OUT, buf); console.log('wrote', OUT, buf.length); });
