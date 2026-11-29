/*
 * searchtools.js (Japanese manual)
 * ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
 *
 * Full-text search for the Japanese Felix manual. Based on the Sphinx
 * searchtools.js used by the English manual, with the English stemmer
 * replaced by a Japanese tokenizer (see JaTokenizer below).
 * _static/build-search-index.cjs loads this file to build searchindex.js
 * with the same tokenizer, so the index and the queries always agree.
 *
 * :copyright: Copyright 2007-2011 by the Sphinx team, see AUTHORS.
 * :license: BSD, see LICENSE for details.
 *
 */

/**
 * Japanese tokenizer.
 *
 * Text is NFKC-normalised (full-width Latin and digits become ASCII,
 * half-width katakana becomes full-width) and lower-cased, then split into
 * runs of Japanese characters (hiragana, katakana including the prolonged
 * sound mark, kanji) and runs of Latin letters and digits.
 *
 * - terms(text): the terms to index for a text: every character of each
 *   Japanese run (unigrams), every overlapping pair (bigrams) and every
 *   Latin word.
 * - queryTerms(word): the terms a query word must match, all of them (AND):
 *   the bigrams of each Japanese run (the character itself for a
 *   one-character run) and the Latin words.
 */
var JaTokenizer = {
  japaneseRun : /[々-〇ぁ-ゟ゠-ヺー-ヿㇰ-ㇿ㐀-䶿一-鿿豈-﫿]+/,
  latinRun : /[0-9a-z_À-ɏ]+/,

  runs : function(text) {
    if (text.normalize)
      text = text.normalize('NFKC');
    text = text.toLowerCase();
    var pattern = new RegExp(this.japaneseRun.source + '|' + this.latinRun.source, 'g');
    var result = [];
    var match;
    while ((match = pattern.exec(text)) !== null)
      result.push({text: match[0], japanese: this.japaneseRun.test(match[0])});
    return result;
  },

  terms : function(text) {
    var seen = {};
    var result = [];
    function add(term) {
      if (!seen.hasOwnProperty(term)) {
        seen[term] = true;
        result.push(term);
      }
    }
    var runs = this.runs(text);
    for (var i = 0; i < runs.length; i++) {
      var run = runs[i].text;
      if (!runs[i].japanese) {
        add(run);
        continue;
      }
      for (var j = 0; j < run.length; j++) {
        add(run.charAt(j));
        if (j + 1 < run.length)
          add(run.substr(j, 2));
      }
    }
    return result;
  },

  queryTerms : function(word) {
    var result = [];
    var runs = this.runs(word);
    for (var i = 0; i < runs.length; i++) {
      var run = runs[i].text;
      if (!runs[i].japanese || run.length == 1) {
        result.push(run);
        continue;
      }
      for (var j = 0; j + 1 < run.length; j++)
        result.push(run.substr(j, 2));
    }
    return result;
  }
};


/**
 * Messages. translations.js has no search messages, so they are given here.
 */
var SearchMessages = {
  searching : '検索中',
  preparing : '検索の準備をしています...',
  results : '検索結果',
  noResults : '検索条件に一致するページは見つかりませんでした。キーワードが正しく入力されているか確認してください。',
  found : '検索が完了しました。条件に一致するページが %s 件見つかりました。'
};


/**
 * Search Module
 */
var Search = {

  _index : null,
  _queued_query : null,
  _pulse_status : -1,

  init : function() {
      var params = $.getQueryParameters();
      if (params.q) {
          var query = params.q[0];
          $('input[name="q"]')[0].value = query;
          this.performSearch(query);
      }
  },

  loadIndex : function(url) {
    $.ajax({type: "GET", url: url, data: null, success: null,
            dataType: "script", cache: true});
  },

  setIndex : function(index) {
    var q;
    this._index = index;
    if ((q = this._queued_query) !== null) {
      this._queued_query = null;
      Search.query(q);
    }
  },

  hasIndex : function() {
      return this._index !== null;
  },

  deferQuery : function(query) {
      this._queued_query = query;
  },

  stopPulse : function() {
      this._pulse_status = 0;
  },

  startPulse : function() {
    if (this._pulse_status >= 0)
        return;
    function pulse() {
      Search._pulse_status = (Search._pulse_status + 1) % 4;
      var dotString = '';
      for (var i = 0; i < Search._pulse_status; i++)
        dotString += '.';
      Search.dots.text(dotString);
      if (Search._pulse_status > -1)
        window.setTimeout(pulse, 500);
    };
    pulse();
  },

  /**
   * perform a search for something
   */
  performSearch : function(query) {
    // create the required interface elements
    this.out = $('#search-results');
    this.title = $('<h2></h2>').text(SearchMessages.searching).appendTo(this.out);
    this.dots = $('<span></span>').appendTo(this.title);
    this.status = $('<p style="display: none"></p>').appendTo(this.out);
    this.output = $('<ul class="search"/>').appendTo(this.out);

    $('#search-progress').text(SearchMessages.preparing);
    this.startPulse();

    // index already loaded, the browser was quick!
    if (this.hasIndex())
      this.query(query);
    else
      this.deferQuery(query);
  },

  query : function(query) {
    // Tokenize the query words; a leading "-" excludes a word.
    var searchterms = [];
    var excluded = [];
    var hlterms = [];
    var tmp = query.split(/\s+/);
    for (var i = 0; i < tmp.length; i++) {
      var word = tmp[i];
      if (word == "")
        continue;
      var toAppend = searchterms;
      if (word.charAt(0) == '-') {
        toAppend = excluded;
        word = word.substr(1);
      }
      else {
        hlterms.push(word.toLowerCase());
      }
      var wordTerms = JaTokenizer.queryTerms(word);
      for (var j = 0; j < wordTerms.length; j++) {
        if (!$.contains(toAppend, wordTerms[j]))
          toAppend.push(wordTerms[j]);
      }
    }
    var highlightstring = '?highlight=' + $.urlencode(hlterms.join(" "));

    var filenames = this._index.filenames;
    var titles = this._index.titles;
    var terms = this._index.terms;
    $('#search-progress').empty();

    // A page matches when it has every required term and no excluded one.
    var titleResults = [];
    var regularResults = [];
    if (searchterms.length) {
      for (var file = 0; file < filenames.length; file++) {
        var valid = true;
        for (var i = 0; i < searchterms.length && valid; i++)
          valid = $.contains(terms[searchterms[i]] || [], file);
        for (var i = 0; i < excluded.length && valid; i++)
          valid = !$.contains(terms[excluded[i]] || [], file);
        if (!valid)
          continue;
        // Pages whose title has every required term come first.
        var titleTerms = JaTokenizer.terms(titles[file]);
        var inTitle = true;
        for (var i = 0; i < searchterms.length && inTitle; i++)
          inTitle = $.contains(titleTerms, searchterms[i]);
        (inTitle ? titleResults : regularResults).push([filenames[file], titles[file]]);
      }
    }

    // Results are displayed from the end of the list, so sort each group
    // descending by title and put the title matches last.
    function byTitleDescending(a, b) {
      var left = a[1].toLowerCase();
      var right = b[1].toLowerCase();
      return (left > right) ? -1 : ((left < right) ? 1 : 0);
    }
    titleResults.sort(byTitleDescending);
    regularResults.sort(byTitleDescending);
    var results = regularResults.concat(titleResults);

    // print the results (the manual has no _sources, so titles only)
    var resultCount = results.length;
    for (var i = results.length - 1; i >= 0; i--) {
      var item = results[i];
      var listItem = $('<li></li>');
      listItem.append($('<a/>').attr('href',
        item[0] + DOCUMENTATION_OPTIONS.FILE_SUFFIX +
        highlightstring).html(item[1]));
      Search.output.append(listItem);
    }
    Search.stopPulse();
    Search.title.text(SearchMessages.results);
    if (!resultCount)
      Search.status.text(SearchMessages.noResults);
    else
      Search.status.text(SearchMessages.found.replace('%s', resultCount));
    Search.status.fadeIn(500);
  }
}

$(document).ready(function() {
  Search.init();
});
