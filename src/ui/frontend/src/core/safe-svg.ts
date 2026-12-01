// -----------------------------------------------------------------------------
// safe-svg -- the cleaning of a picture that comes from outside.
//
// The icons of the extensions are drawn in the page of the editor. A picture
// is not only a picture: SVG may carry a program -- a script, or a handler of
// an event -- and a program that is drawn in the page of the editor runs with
// the name of the editor. The icon of an extension is a file that the
// extension wrote, so it is a file of a stranger.
//
// The picture is therefore cleaned before it is drawn. What is kept:
//
//   * the shapes of the picture and the paint of a shape,
//   * the definitions that a shape refers to -- a gradient, a clip.
//
// What is thrown away:
//
//   * every program: a script, a handler of an event, a link,
//   * every element that may hold anything else -- a page of its own, a
//     picture of its own, a style of its own,
//   * every name that may reach outside of the picture.
//
// The answer is a text that may be drawn. A picture that cannot be cleaned
// is not drawn at all: an empty answer is better than a program.
//
// The answer is put together again out of the parts that were kept, and
// never out of the text that came in. A picture that is broken, or that is
// broken on purpose, therefore cannot put a program into the answer: the
// worst that can happen to it is that it is emptied.
// -----------------------------------------------------------------------------

// The elements that may be in a picture.
//
// The list is short on purpose. A shape and the paint of a shape are all
// that an icon of an activity bar needs.
const ALLOWED_ELEMENTS = new Set([
  'svg', 'g', 'path', 'circle', 'ellipse', 'line', 'polyline', 'polygon',
  'rect', 'text', 'tspan', 'defs', 'linearGradient', 'radialGradient', 'stop',
  'clipPath', 'mask', 'title', 'desc',
]);

// The elements whose text is a text and not a shape.
//
// The text of any other element is thrown away: the text of a script is a
// program, not a text.
const TEXT_ELEMENTS = new Set(['text', 'tspan', 'title', 'desc']);

// The names that a shape may carry.
//
// There is no name that may reach outside of the picture: no "href", no
// "src", no "style". A name that is not on this list is thrown away.
const ALLOWED_ATTRIBUTES = new Set([
  'viewBox', 'preserveAspectRatio', 'xmlns', 'version', 'width', 'height',
  'd', 'cx', 'cy', 'r', 'rx', 'ry', 'x', 'y', 'x1', 'y1', 'x2', 'y2',
  'points', 'transform', 'offset', 'gradientUnits', 'gradientTransform',
  'spreadMethod', 'fill', 'fill-opacity', 'fill-rule', 'stroke',
  'stroke-width', 'stroke-linecap', 'stroke-linejoin', 'stroke-dasharray',
  'stroke-dashoffset', 'stroke-opacity', 'stroke-miterlimit', 'opacity',
  'color', 'clip-path', 'clip-rule', 'mask', 'id', 'font-family',
  'font-size', 'font-weight', 'text-anchor', 'dominant-baseline',
  'stop-color', 'stop-opacity', 'letter-spacing', 'word-spacing',
  'text-decoration', 'writing-mode', 'display', 'visibility',
]);

// The characters that a name may hold.
//
// There is no quote, no backslash and no ampersand: a name that holds one
// of them could end the name of another one.
const SAFE_VALUE = /^[A-Za-z0-9\s.,:;!?#%()\[\]+\-*/=_~^@|<>{}]*$/;

// The characters that a path may hold.
const SAFE_PATH = /^[MmZzLlHhVvCcSsQqTtAa0-9eE.,\s+\-]*$/;

// Tells whether a name may be kept.
//
// A name that points at something is only kept when it points at a name that
// is inside the picture itself.
export function isSafeSvgValue(name: string, value: string): boolean {
  if (typeof value !== 'string' || value.length > 4096) return false;

  // A name may not hold a program.
  const lower = value.toLowerCase();
  if (lower.includes('javascript:') || lower.includes('vbscript:')) return false;
  if (lower.includes('expression(')) return false;
  if (lower.includes('data:')) return false;
  if (lower.includes('<') || lower.includes('>')) return false;
  if (value.includes('\\')) return false;
  if (value.includes('&')) return false;
  if (value.includes('"') || value.includes("'")) return false;

  // A name that reaches out of the picture is only kept when it reaches a
  // name of the picture itself.
  if (lower.includes('url(')) {
    return /^url\(#[A-Za-z0-9_-]+\)$/.test(value.trim());
  }

  if (name === 'd' || name === 'points') return SAFE_PATH.test(value);

  return SAFE_VALUE.test(value);
}

// The text of a node, with the characters that end a name escaped.
function escapeText(text: string): string {
  const amp = String.fromCharCode(38);
  const quot = String.fromCharCode(34);
  return text
    .split(amp).join(amp + 'amp;')
    .split('<').join(amp + 'lt;')
    .split('>').join(amp + 'gt;')
    .split(quot).join(amp + 'quot;');
}

// One tag of the picture.
interface Tag {
  name: string;
  attributes: { name: string; value: string }[];
  selfClosing: boolean;
  end: number;
}

// Reads one tag of the picture.
//
// The answer is nothing when the tag is not one that may be read at all.
function readTag(text: string, start: number): Tag | null {
  let index = start + 1;
  const nameMatch = /^[A-Za-z][A-Za-z0-9:-]*/.exec(text.slice(index));
  if (!nameMatch) return null;
  const name = nameMatch[0];
  index += name.length;

  const attributes: { name: string; value: string }[] = [];
  let selfClosing = false;

  while (index < text.length) {
    while (index < text.length && /\s/.test(text[index])) index++;
    if (index >= text.length) break;

    if (text[index] === '>') { index++; break; }
    if (text[index] === '/' && text[index + 1] === '>') {
      selfClosing = true;
      index += 2;
      break;
    }
    if (text[index] === '/') { index++; continue; }

    const attributeMatch = /^[A-Za-z_:][A-Za-z0-9_:.-]*/.exec(text.slice(index));
    if (!attributeMatch) { index++; continue; }
    const attributeName = attributeMatch[0];
    index += attributeName.length;

    let look = index;
    while (look < text.length && /\s/.test(text[look])) look++;

    let value = '';
    if (text[look] === '=') {
      look++;
      while (look < text.length && /\s/.test(text[look])) look++;
      const quote = text[look];
      if (quote === '"' || quote === "'") {
        const end = text.indexOf(quote, look + 1);
        if (end === -1) {
          value = text.slice(look + 1);
          look = text.length;
        } else {
          value = text.slice(look + 1, end);
          look = end + 1;
        }
      } else {
        const unquoted = /^[^\s>]*/.exec(text.slice(look));
        value = unquoted ? unquoted[0] : '';
        look += value.length;
      }
      index = look;
    }

    attributes.push({ name: attributeName, value });
  }

  return { name, attributes, selfClosing, end: index };
}

// Cleans a picture.
//
// The answer is a text that may be drawn, or an empty text when the picture
// is not one that may be drawn.
export function sanitizeSvg(markup: string): string {
  if (!markup || typeof markup !== 'string') return '';

  const text = markup.trim();
  if (!text.startsWith('<')) return '';

  const out: string[] = [];
  const open: string[] = [];
  let index = 0;
  let sawRoot = false;
  let textBuffer = '';

  const flushText = () => {
    if (!textBuffer) return;
    // The text of an element is only kept when the element is one that
    // holds a text.
    if (open.length > 0 && TEXT_ELEMENTS.has(open[open.length - 1])) {
      const trimmed = textBuffer.trim();
      if (trimmed) out.push(escapeText(trimmed));
    }
    textBuffer = '';
  };

  while (index < text.length) {
    const next = text.indexOf('<', index);
    if (next === -1) {
      textBuffer += text.slice(index);
      break;
    }
    textBuffer += text.slice(index, next);
    index = next;

    // The parts that are not elements at all.
    if (text.startsWith('<!--', index)) {
      const end = text.indexOf('-->', index + 4);
      index = end === -1 ? text.length : end + 3;
      continue;
    }
    if (text.startsWith('<![CDATA[', index)) {
      const end = text.indexOf(']]>', index + 9);
      index = end === -1 ? text.length : end + 3;
      continue;
    }
    if (text.startsWith('<?', index)) {
      const end = text.indexOf('>', index + 2);
      index = end === -1 ? text.length : end + 1;
      continue;
    }
    if (text.startsWith('<!', index)) {
      const end = text.indexOf('>', index + 2);
      index = end === -1 ? text.length : end + 1;
      continue;
    }

    // The end of an element.
    if (text.startsWith('</', index)) {
      const nameMatch = /^<\/\s*([A-Za-z][A-Za-z0-9:-]*)\s*>/.exec(text.slice(index));
      if (!nameMatch) {
        index++;
        continue;
      }
      flushText();
      const name = nameMatch[1];
      const at = open.lastIndexOf(name);
      if (at !== -1) {
        for (let i = open.length - 1; i >= at; i--) {
          out.push(`</${open[i]}>`);
        }
        open.length = at;
      }
      index += nameMatch[0].length;
      continue;
    }

    // The beginning of an element.
    const tag = readTag(text, index);
    if (!tag) {
      index++;
      continue;
    }
    flushText();
    index = tag.end;

    if (!ALLOWED_ELEMENTS.has(tag.name)) {
      // The element is thrown away. The text below it is read as it comes,
      // and every element in it is judged on its own.
      continue;
    }

    if (tag.name === 'svg') {
      if (sawRoot) continue;
      sawRoot = true;
    } else if (!sawRoot) {
      continue;
    }

    const parts: string[] = [`<${tag.name}`];
    for (const attribute of tag.attributes) {
      if (!ALLOWED_ATTRIBUTES.has(attribute.name)) continue;
      if (attribute.name.startsWith('on')) continue;
      if (!isSafeSvgValue(attribute.name, attribute.value)) continue;
      parts.push(`${attribute.name}="${escapeText(attribute.value)}"`);
    }

    if (tag.selfClosing) {
      out.push(`${parts.join(' ')} />`);
      continue;
    }

    out.push(`${parts.join(' ')}>`);
    open.push(tag.name);
  }

  flushText();

  // Every element that is still open is closed.
  for (let i = open.length - 1; i >= 0; i--) {
    out.push(`</${open[i]}>`);
  }

  if (!sawRoot) return '';
  return out.join('');
}
