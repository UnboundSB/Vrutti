// -----------------------------------------------------------------------------
// safe-css -- the cleaning of a style that comes from outside.
//
// The style of an extension may reach the page of the editor: the editor
// draws itself with the style of an extension, and an extension that gives
// a theme gives a style with it. That is the way the reference editor works
// as well.
//
// A style, though, is not only a style. A style may reach out of the page:
//
//   * a picture that is asked for by name (`url(...)`) makes the page ask
//     the network for it -- and the answer may carry away what is in the
//     page: a name of a file, a word of a document, the name of the user,
//   * a rule that is imported (`@import`) does the same,
//   * a program that is written in a name (`expression(...)`, a behaviour
//     of an old program, a binding of another kind) runs with the name of
//     the editor.
//
// So the style is cleaned before it is drawn. What is kept:
//
//   * every rule, every name and every value of a rule,
//   * a picture that is inside the page itself (`data:`).
//
// What is thrown away:
//
//   * every picture that is named from the outside,
//   * every import,
//   * every program,
//   * every name that hides itself behind an escape.
//
// The answer is put together again out of the parts that were kept, and
// never out of the text that came in: a style that is broken, or that is
// broken on purpose, therefore cannot put a program into the answer.
// -----------------------------------------------------------------------------

// How long a style may be.
const MAX_LENGTH = 256 * 1024;

// The names of the programs that may hide in a style.
const FORBIDDEN = [
  'expression(',
  'javascript:',
  'vbscript:',
  'behavior:',
  '-moz-binding',
  'binding:',
];

// Decodes the escapes of a style.
//
// A name may hide behind an escape: `u\72 l(...)` is `url(...)` to the
// browser and is not to the eye. The escapes are therefore read out before
// anything is looked for.
function decodeEscapes(text: string): string {
  let out = '';
  for (let i = 0; i < text.length; i++) {
    const c = text[i];
    if (c !== '\\') {
      out += c;
      continue;
    }

    // The escape of a character of the page: `\a` is `a`.
    const next = text[i + 1];
    if (next !== undefined && /[0-9a-fA-F]/.test(next)) {
      let hex = '';
      let j = i + 1;
      while (j < text.length && hex.length < 6 && /[0-9a-fA-F]/.test(text[j])) {
        hex += text[j];
        j++;
      }
      // A space after the escape is the end of it.
      if (text[j] === ' ') j++;
      const code = parseInt(hex, 16);
      out += Number.isFinite(code) && code > 0 ? String.fromCharCode(code) : '';
      i = j - 1;
      continue;
    }

    if (next !== undefined) {
      out += next;
      i++;
      continue;
    }

    // A backslash at the end of the text is a backslash and nothing else.
    out += c;
  }
  return out;
}

// Removes the comments of a style.
function removeComments(text: string): string {
  let out = '';
  let i = 0;
  while (i < text.length) {
    if (text.startsWith('/*', i)) {
      const end = text.indexOf('*/', i + 2);
      i = end === -1 ? text.length : end + 2;
      // A comment is a space, so that two words are not made one.
      out += ' ';
      continue;
    }
    out += text[i];
    i++;
  }
  return out;
}

// Removes the imports of a style.
//
// An import is a rule of its own: `@import "somewhere";` or
// `@import url(somewhere);`.
function removeImports(text: string): string {
  const pattern = /@import\b[^;{]*;?/gi;
  return text.replace(pattern, '');
}

// Tells whether a picture may be asked for.
//
// A picture that is inside the page itself is held in the text of the page
// and may stay. A picture that is named from the outside may not: the page
// would go and ask the network for it.
function isAllowedUrl(value: string): boolean {
  const text = value.trim().replace(/^['"]|['"]$/g, '').toLowerCase();
  if (!text) return false;
  if (text.startsWith('data:')) return true;
  return false;
}

// Removes the pictures that are named from the outside, and the programs.
//
// The name of a picture is replaced by nothing: the name of a picture that
// is not allowed leaves a name that means nothing, and the rule that holds
// it is a rule that the browser throws away. The rule itself is kept: the
// style of an extension is still the style of an extension.
function stripOutwardNames(text: string): string {
  let out = '';
  let i = 0;

  while (i < text.length) {
    const lower = text.slice(i).toLowerCase();

    // A picture that is asked for by name: `url(...)`.
    const urlAt = lower.indexOf('url(');
    if (urlAt !== -1) {
      const end = text.indexOf(')', i + urlAt + 4);
      if (end === -1) {
        // The name never ends: nothing of it may stay.
        break;
      }
      const value = text.slice(i + urlAt + 4, end);
      if (!isAllowedUrl(value)) {
        out += ' ';
        i = end + 1;
        continue;
      }
      out += text.slice(i, i + urlAt + 4) + value + ')';
      i = end + 1;
      continue;
    }

    // A program that is written in a name.
    let program = -1;
    for (const name of FORBIDDEN) {
      const at = lower.indexOf(name);
      if (at !== -1 && (program === -1 || at < program)) program = at;
    }
    if (program !== -1) {
      // The name of the program is thrown away and what follows it with it.
      const end = text.indexOf(';', i + program);
      const brace = text.indexOf('}', i + program);
      let stop = end === -1 ? text.length : end + 1;
      if (brace !== -1 && brace + 1 < stop) stop = brace + 1;
      out += ' ';
      i = stop;
      continue;
    }

    out += text[i];
    i++;
  }

  return out;
}

// Cleans a style.
//
// The answer is a style that may be drawn, or an empty text when the style
// is not one that may be drawn.
export function sanitizeCss(css: string): string {
  if (!css || typeof css !== 'string') return '';

  let text = css.slice(0, MAX_LENGTH);

  // The escapes are read out first, so that a name cannot hide behind one.
  text = decodeEscapes(text);
  text = removeComments(text);
  text = removeImports(text);
  text = stripOutwardNames(text);

  // A name of a program may still be there in another shape.
  const lower = text.toLowerCase();
  for (const name of FORBIDDEN) {
    if (lower.includes(name)) return '';
  }

  // A picture that is asked for from the outside may still be there.
  let at = 0;
  while (at < text.length) {
    const found = text.toLowerCase().indexOf('url(', at);
    if (found === -1) break;
    const end = text.indexOf(')', found + 4);
    if (end === -1) return '';
    if (!isAllowedUrl(text.slice(found + 4, end))) return '';
    at = end + 1;
  }

  return text;
}
