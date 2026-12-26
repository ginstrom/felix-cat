// Checks the English manual's search: node tools/test-manual-search.cjs
// Runs the published searchtools.js and searchindex.js with a minimal stand-in
// for jQuery, and compares the pages found for queries that differ only in case (#210).
const assert = require('node:assert');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

const manual = path.join(__dirname, '..', 'docs', 'manual', 'en');

// The page names that a query finds, in alphabetical order.
function search(query) {
  const found = [];
  const element = {
    ready() {}, appendTo: () => element, append: () => element, text: () => element,
    attr(name, value) { if (name === 'href') found.push(value); return element; },
    slideDown(speed, done) { done(); return element; },
    fadeIn: () => element, empty: () => element, html: () => element, find: () => element, hide: () => element,
  };
  const $ = () => element;
  Object.assign($, {
    contains: (list, item) => list.includes(item),
    urlencode: encodeURIComponent,
    each: (list, fn) => { for (const key in list) fn.call(list[key], key, list[key]); },
    get: () => {},
  });
  const context = {
    $, jQuery: $, document: {}, window: {}, _: text => text,
    $u: { indexOf: (list, item) => list.indexOf(item) },
    DOCUMENTATION_OPTIONS: { FILE_SUFFIX: '.html', HAS_SOURCE: false, URL_ROOT: '' },
    Scorer: undefined, setTimeout: fn => fn(), console,
  };
  vm.createContext(context);
  for (const file of ['_static/searchtools.js', 'searchindex.js']) {
    vm.runInContext(fs.readFileSync(path.join(manual, file), 'utf8'), context);
  }
  vm.runInContext('Search.out = Search.title = Search.status = Search.output = $(); Search.stopPulse = () => {};', context);
  context.query = query;
  vm.runInContext('Search.query(query)', context);
  return found.map(url => url.split('?')[0]).sort();
}

const cases = [
  ['installation', 'Installation', 'INSTALLATION'],
  ['ignore width', 'Ignore width', 'Ignore Width'],
  ['the glossary', 'The Glossary'],       // "the" is ignored in any case
  ['glossary -installation', 'Glossary -Installation'],
];
for (const [lower, ...variants] of cases) {
  const expected = search(lower);
  assert.ok(expected.length > 0, `"${lower}" finds no page`);
  for (const variant of variants) {
    assert.deepStrictEqual(search(variant), expected, `"${variant}" and "${lower}" find different pages`);
  }
}
assert.deepStrictEqual(search('zzznotaword'), []);
console.log(`Manual search: ${cases.length} queries give the same pages in any case.`);
