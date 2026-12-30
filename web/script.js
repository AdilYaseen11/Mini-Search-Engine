// script.js
// Cosmic search page. Plain JavaScript, no framework.
//
//   1  Settings                 7  Dashboard
//   2  DEMO data (sample only)  8  How it works
//   3  REAL C++ API             9  Document constellation
//   4  Text helpers            10  Add document, menu, small things
//   5  Search and results      11  Space graphics (nebula, stars, galaxy)
//   6  Autocomplete, recent    12  Start

// ==================== 1 SETTINGS ====================

const API_BASE = "";              // "" = the same server that sent this page
const MIN_LOADING_TIME = 450;     // ms, so that the loading animation can be seen

const $ = id => document.getElementById(id);

// ==================== 2 DEMO DATA (SAMPLE ONLY) ====================
// Used ONLY when the C++ server is not running, for example when index.html
// is opened with a double click. The page then says "Demo mode".
// Nothing in this part is ever mixed with answers from C++.

const DEMO_DOCUMENTS = [
  { id: 1, title: "C++ Programming", description: "C++ tutorials and examples for beginners to advanced level.", url: "https://www.learncpp.com/" },
  { id: 2, title: "Data Structures", description: "Learn about data structures and algorithms in C++.", url: "https://www.geeksforgeeks.org/dsa/data-structures/" },
  { id: 3, title: "Machine Learning", description: "An introduction to machine learning and its types.", url: "https://en.wikipedia.org/wiki/Machine_learning" },
  { id: 4, title: "Python Basics", description: "Python programming tutorial for beginners.", url: "https://docs.python.org/3/tutorial/" },
  { id: 5, title: "Hash Table", description: "A data structure that maps keys to values using a hash function.", url: "https://en.wikipedia.org/wiki/Hash_table" },
  { id: 6, title: "Inverted Index", description: "An index that maps each word to the documents that contain it.", url: "https://en.wikipedia.org/wiki/Inverted_index" },
  { id: 7, title: "Merge Sort", description: "A stable divide and conquer sorting algorithm.", url: "https://en.wikipedia.org/wiki/Merge_sort" },
  { id: 8, title: "Linked List", description: "A linear collection of nodes connected by pointers.", url: "https://en.wikipedia.org/wiki/Linked_list" },
  { id: 9, title: "Trie", description: "A tree for storing strings by their prefixes.", url: "https://en.wikipedia.org/wiki/Trie" },
  { id: 10, title: "Web Search Engine", description: "Software that finds and ranks web pages for a query.", url: "https://en.wikipedia.org/wiki/Search_engine" }
];

const DEMO_KEYWORD_COUNT = 218;   // the console prints this number for the 15 documents of the project
const demoHistory = [];

// demoApi has the same functions as realApi (part 3), so the page can use either.
const demoApi = {
  async search(query, top) {
    if (query.trim()) demoHistory.unshift(query);
    const keywords = [...new Set(getWords(query))];
    let results = [];
    for (const doc of DEMO_DOCUMENTS) {
      let points = 0;                                   // title 3, description 2
      for (const word of keywords) {
        if (getWords(doc.title).includes(word)) points += 3;
        if (getWords(doc.description).includes(word)) points += 2;
      }
      if (points > 0) results.push({ ...doc, score: Math.round(points * 100 / (5 * keywords.length)) });
    }
    results.sort((a, b) => b.score - a.score);
    const total = results.length;
    if (top > 0) results = results.slice(0, top);

    let status = "ok", message = "";
    if (keywords.length === 0) {
      status = "only_common_words";
      message = "Your search only has common words like \"the\" or \"and\". Please enter a more specific keyword.";
    } else if (total === 0) {
      status = "no_results";
      message = `No Results Found for "${query}".`;
    }
    // no "seconds" here: search time is shown only when C++ measured it
    return { query, status, message, keywords, count: results.length, total, results };
  },
  async suggest(prefix) {
    const last = prefix.toLowerCase().split(/\s+/).pop();
    const words = [...new Set(DEMO_DOCUMENTS.flatMap(d => getWords(d.title + " " + d.description)))];
    return words.filter(w => w.startsWith(last)).sort().slice(0, 6).map(word =>
      ({ word, documents: DEMO_DOCUMENTS.filter(d => getWords(d.title + " " + d.description).includes(word)).length }));
  },
  async history() { return demoHistory.slice(0, 6); },
  async documents() { return DEMO_DOCUMENTS; },
  async add() { return { success: false, message: "Demo mode cannot save documents. Start run_website.bat first." }; }
};

// ==================== 3 REAL C++ API ====================
// Every request to the C++ server (WebServer.h) is in this part.

async function getJson(address, options) {
  return (await fetch(API_BASE + address, options)).json();
}

const realApi = {
  // GET /search -> { query, status, message, keywords, count, total, seconds, results }
  search: (query, top) => getJson("/search?q=" + encodeURIComponent(query) + "&top=" + top),
  // GET /suggest -> words from the Trie
  suggest: async prefix => (await getJson("/suggest?prefix=" + encodeURIComponent(prefix))).suggestions,
  // GET /history -> recent searches from the Stack, newest first
  history: async () => (await getJson("/history")).history,
  // GET /documents -> id, title, description and url of every document
  documents: async () => (await getJson("/documents")).documents,
  // POST /add -> { success, id, message }
  add: fields => getJson("/add", { method: "POST", body: new URLSearchParams(fields) })
};

let api = realApi;
let isDemo = false;
let documents = [];

// The small text in the menu that says where the data comes from
function showMode(text, live) {
  $("mode").textContent = text;
  $("mode").className = "mode " + (live ? "live" : "demo");
}

// Asks the C++ server for its documents. No answer = demo mode.
async function connect() {
  try {
    if (location.protocol === "file:") throw new Error("opened without a server");
    documents = await realApi.documents();
    api = realApi;
    isDemo = false;
  } catch (error) {
    api = demoApi;
    isDemo = true;
    documents = await demoApi.documents();
  }
  showMode(isDemo ? "Demo mode" : "C++ server connected", !isDemo);
  $("mode").title = isDemo ? "The C++ server is not running, so this is sample data. Start run_website.bat and open http://127.0.0.1:8080" : "";
}

// ==================== 4 TEXT HELPERS ====================
// The same steps as TextProcessor.h and HashTable.h. They are used for
// highlighting and for the "How it works" section, not for the real search.

const STOP_WORDS = ["a", "an", "and", "are", "as", "at", "be", "by", "for", "from",
  "in", "into", "is", "it", "its", "of", "on", "or", "that", "the",
  "this", "to", "was", "were", "with", "http", "https", "www", "com"];
const TABLE_SIZE = 101;

// "Learn C++, learn!" -> learn, c++, learn
function getWords(text) {
  return text.toLowerCase().replace(/[^a-z0-9+#]/g, " ").split(" ")
    .filter(word => /[a-z0-9]/.test(word) && !STOP_WORDS.includes(word));
}

function hashFunction(word) {
  let hash = 0;
  for (let i = 0; i < word.length; i++) hash = (hash * 31 + word.charCodeAt(i)) % TABLE_SIZE;
  return hash;
}

// Text from the server is escaped before it is put in the page.
function escapeHtml(text) {
  return String(text).replace(/[&<>"']/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
}

// Puts <mark> around the searched keywords
function highlight(text, keywords) {
  if (keywords.length === 0) return escapeHtml(text);
  const words = keywords.map(word => word.replace(/[.*+?^${}()|[\]\\]/g, "\\$&")).join("|");
  const pattern = new RegExp("(^|[^a-z0-9+#])(" + words + ")(?![a-z0-9+#])", "gi");
  let html = "", position = 0;
  for (const match of text.matchAll(pattern)) {
    const start = match.index + match[1].length;
    html += escapeHtml(text.slice(position, start)) + "<mark>" + escapeHtml(match[2]) + "</mark>";
    position = start + match[2].length;
  }
  return html + escapeHtml(text.slice(position));
}

function safeUrl(url) { return /^https?:\/\//i.test(url) ? url : "#"; }
function shorten(text, max) { return text.length > max ? text.slice(0, max).trim() + "..." : text; }
function plural(number, word) { return number + " " + word + (number === 1 ? "" : "s"); }
function wait(ms) { return new Promise(done => setTimeout(done, ms)); }

// How many letters must change to turn word a into word b ("Did you mean")
function editDistance(a, b) {
  const d = [];
  for (let i = 0; i <= a.length; i++) {
    d.push([i]);
    for (let j = 1; j <= b.length; j++) {
      if (i === 0) { d[i][j] = j; continue; }
      const change = a[i - 1] === b[j - 1] ? 0 : 1;
      d[i][j] = Math.min(d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + change);
    }
  }
  return d[a.length][b.length];
}

// The nearest word in the titles and descriptions, or the same word
function nearestWord(word) {
  let best = word;
  let bestDistance = word.length <= 4 ? 2 : 3;
  for (const known of documents.flatMap(d => getWords(d.title + " " + d.description))) {
    const distance = editDistance(word, known);
    if (distance < bestDistance) { best = known; bestDistance = distance; }
  }
  return best;
}

// ==================== 5 SEARCH AND RESULTS ====================

const queryInput = $("query");
let topK = 0;                 // 0 = all results
let searchNumber = 0;         // an old, slow answer must not replace a new one
let searchCount = 0;          // searches since the page was opened
let lastSearch = null;        // last answer, used in "How it works"

async function runSearch(query) {
  const myNumber = ++searchNumber;
  queryInput.value = query;
  $("clearButton").hidden = query === "";
  hideSuggestions();

  // Empty search box: say so, do not ask the server
  if (!query.trim()) {
    $("searchHint").textContent = "Type a keyword first, then press Search.";
    $("searchForm").classList.remove("shake");
    void $("searchForm").offsetWidth;              // restarts the shake animation
    $("searchForm").classList.add("shake");
    queryInput.focus();
    return;
  }

  $("searchHint").textContent = "";
  document.body.classList.add("searched");
  searchDust.resize();                             // the search bar is smaller now
  $("results").hidden = false;
  $("resultsTitle").textContent = `Results for "${query.trim()}"`;
  $("resultsMeta").textContent = "";
  $("resultList").innerHTML = "";
  $("empty").hidden = true;
  $("loading").hidden = false;
  window.scrollTo(0, 0);
  warp = 1;                                        // the galaxy speeds up (part 11)

  let data;
  try {
    [data] = await Promise.all([api.search(query, topK), wait(MIN_LOADING_TIME)]);
  } catch (error) {
    if (myNumber !== searchNumber) return;
    $("loading").hidden = true;
    showMode("C++ server stopped", false);
    showEmpty("The C++ server stopped answering", "Start run_website.bat again, then try once more.",
      `<button class="button" type="button" data-search="${escapeHtml(query)}">Try again</button>`);
    return;
  }
  if (myNumber !== searchNumber) return;           // a newer search has started

  $("loading").hidden = true;
  if (!isDemo) showMode("C++ server connected", true);
  lastSearch = data;
  searchCount++;
  showResults(data);
  showStats();
  showStep(currentStep);
  loadRecent();
}

function showResults(data) {
  if (data.status !== "ok") { showProblem(data); return; }

  let text = data.count < data.total ? `Top ${data.count} of ${plural(data.total, "result")}` : plural(data.total, "result");
  if (isDemo) text += " from sample data (demo mode)";
  else text += data.seconds >= 0.000001 ? ` in ${data.seconds.toFixed(6)} seconds` : " in less than 1 millisecond";
  $("resultsMeta").textContent = text;
  $("resultList").innerHTML = data.results.map((r, i) => resultHtml(r, i, data.keywords)).join("");
}

function resultHtml(r, i, keywords) {
  const url = escapeHtml(safeUrl(r.url));
  return `
    <li class="result" style="--i:${Math.min(i, 8)};--score:${r.score}">
      <div class="ring" role="img" aria-label="Relevance score ${r.score} percent">
        <svg viewBox="0 0 92 92" aria-hidden="true">
          <circle cx="46" cy="46" r="42"/><circle class="value" cx="46" cy="46" r="42" pathLength="100"/>
        </svg>
        <b aria-hidden="true">${r.score}%<small>score</small></b>
      </div>
      <div>
        <h3><a href="${url}" target="_blank" rel="noopener">${highlight(r.title, keywords)}</a></h3>
        <p>${highlight(shorten(r.description, 200), keywords)}</p>
        <a class="url" href="${url}" target="_blank" rel="noopener">${escapeHtml(r.url)}</a>
        ${matchesHtml(r, keywords)}
      </div>
    </li>`;
}

// Shows which keywords matched and where, and how the score was made.
// Rule from SearchEngine.h: title 3 points, description 2, content up to 3.
// The server does not send the content, so content points = all other points.
function matchesHtml(r, keywords) {
  const titleWords = getWords(r.title);
  const descriptionWords = getWords((documents.find(d => d.id === r.id) || r).description);
  let title = 0, description = 0, chips = "";
  for (const word of keywords) {
    const places = [];
    if (titleWords.includes(word)) { title += 3; places.push("title"); }
    if (descriptionWords.includes(word)) { description += 2; places.push("description"); }
    if (places.length === 0 && keywords.length === 1) places.push("content");
    if (places.length > 0) chips += `<li>${escapeHtml(word)} <span>in ${places.join(" and ")}</span></li>`;
  }

  const maxPoints = 8 * keywords.length;
  if (isDemo || maxPoints > 100) return `<ul class="matches" aria-label="Matching keywords">${chips}</ul>`;

  const total = Math.round(r.score * maxPoints / 100);
  const content = Math.max(0, total - title - description);
  if (content > 0 && keywords.length > 1) chips += `<li><span>more matches in the content</span></li>`;
  return `<ul class="matches" aria-label="Matching keywords">${chips}</ul>
    <details><summary>Why ${r.score}%?</summary>
      Title ${title} + description ${description} + content ${content} = ${total} of ${maxPoints} points
    </details>`;
}

function showEmpty(title, text, extraHtml) {
  $("empty").innerHTML = `<div class="lost" aria-hidden="true"></div><h3>${escapeHtml(title)}</h3><p>${escapeHtml(text)}</p>${extraHtml}`;
  $("empty").hidden = false;
}

// No results, only common words, or no documents
function showProblem(data) {
  let extra = "";
  if (data.status === "no_results") {
    const better = data.keywords.map(nearestWord).join(" ");
    if (better !== data.keywords.join(" "))
      extra = `<div class="chips"><span>Did you mean</span><button type="button" data-search="${escapeHtml(better)}">${escapeHtml(better)}</button></div>`;
    showEmpty("Nothing in this part of space", data.message + " Check the spelling or try another keyword.", extra);
  } else {
    showEmpty("This search needs a keyword", data.message, extra);
  }
}

// Also puts the search in the address bar (?q=python) for Back and refresh
function startSearch(query) {
  if (query.trim()) changeAddress("?q=" + encodeURIComponent(query));
  return runSearch(query);
}

function changeAddress(address) {
  try { history.pushState(null, "", address); } catch (error) { /* some browsers forbid it for local files */ }
}

function showHome() {
  searchNumber++;                                  // forget a search that is still running
  document.body.classList.remove("searched");
  searchDust.resize();
  $("results").hidden = true;
  $("clearButton").hidden = true;
  $("searchHint").textContent = "";
  queryInput.value = "";
  hideSuggestions();
}

function openFromAddress() {
  const query = new URLSearchParams(location.search).get("q");
  if (query) { if (!lastSearch || lastSearch.query !== query || $("results").hidden) runSearch(query); }
  else showHome();
}
window.addEventListener("popstate", openFromAddress);

$("searchForm").addEventListener("submit", event => {
  event.preventDefault();
  startSearch(queryInput.value);
});

$("homeLink").addEventListener("click", event => {
  event.preventDefault();
  changeAddress(location.pathname);
  showHome();
  window.scrollTo(0, 0);
});

$("clearButton").addEventListener("click", () => {
  queryInput.value = "";
  $("clearButton").hidden = true;
  hideSuggestions();
  queryInput.focus();
});

$("topK").addEventListener("click", event => {
  const button = event.target.closest("button");
  if (!button) return;
  topK = Number(button.dataset.top);
  document.querySelectorAll("#topK button").forEach(b => b.setAttribute("aria-pressed", b === button));
  if (lastSearch) runSearch(lastSearch.query);
});

// Any button with data-search starts that search
document.addEventListener("click", event => {
  const button = event.target.closest("[data-search]");
  if (button) startSearch(button.dataset.search);
});

// ==================== 6 AUTOCOMPLETE AND RECENT SEARCHES ====================

const suggestionBox = $("suggestions");
let suggestions = [];
let activeIndex = -1;
let suggestTimer = null;

function hideSuggestions() {
  clearTimeout(suggestTimer);
  suggestions = [];
  activeIndex = -1;
  suggestionBox.hidden = true;
  queryInput.setAttribute("aria-expanded", "false");
  queryInput.removeAttribute("aria-activedescendant");
}

function showSuggestions(items) {
  if (items.length === 0) { hideSuggestions(); return; }
  suggestions = items;
  activeIndex = -1;
  const typed = queryInput.value.toLowerCase().split(/\s+/).pop();
  suggestionBox.innerHTML = items.map((s, i) => {
    const same = s.word.startsWith(typed) ? typed.length : 0;
    return `<li role="option" id="option${i}" data-index="${i}" aria-selected="false">
      <div>${escapeHtml(s.word.slice(0, same))}<b>${escapeHtml(s.word.slice(same))}</b></div>
      <span>${plural(s.documents, "document")}</span></li>`;
  }).join("");
  suggestionBox.hidden = false;
  queryInput.setAttribute("aria-expanded", "true");
}

// Replaces the last word with the chosen suggestion
function applySuggestion(index) {
  const parts = queryInput.value.split(/\s+/);
  parts[parts.length - 1] = suggestions[index].word;
  queryInput.value = parts.join(" ");
  hideSuggestions();
}

queryInput.addEventListener("input", () => {
  const value = queryInput.value;
  $("clearButton").hidden = value === "";
  $("searchHint").textContent = "";
  dustEnergy = 1;                                  // the particles react (part 11)
  clearTimeout(suggestTimer);
  if (!value.trim() || /\s$/.test(value)) { hideSuggestions(); return; }
  suggestTimer = setTimeout(async () => {
    const numberBefore = searchNumber;
    const items = await api.suggest(value).catch(() => []);
    if (queryInput.value === value && searchNumber === numberBefore) showSuggestions(items);
  }, 120);
});

// Arrows = move, Enter = choose and search, Tab = complete the word
queryInput.addEventListener("keydown", event => {
  const n = suggestions.length;
  if (n === 0) return;
  if (event.key === "ArrowDown" || event.key === "ArrowUp") {
    event.preventDefault();
    if (event.key === "ArrowDown") activeIndex = (activeIndex + 1) % n;
    else activeIndex = activeIndex <= 0 ? n - 1 : activeIndex - 1;
    suggestionBox.querySelectorAll("li").forEach((li, i) => {
      li.classList.toggle("active", i === activeIndex);
      li.setAttribute("aria-selected", i === activeIndex);
    });
    queryInput.setAttribute("aria-activedescendant", "option" + activeIndex);
  } else if (event.key === "Enter" && activeIndex >= 0) {
    applySuggestion(activeIndex);                  // then the form is submitted
  } else if (event.key === "Tab" && !event.shiftKey) {
    event.preventDefault();
    applySuggestion(Math.max(activeIndex, 0));
  } else if (event.key === "Escape") {
    hideSuggestions();
  }
});

suggestionBox.addEventListener("mousedown", event => {
  const li = event.target.closest("li");
  if (!li) return;
  event.preventDefault();
  applySuggestion(Number(li.dataset.index));
  startSearch(queryInput.value);
});
queryInput.addEventListener("blur", hideSuggestions);

async function loadRecent() {
  const list = [...new Set(await api.history().catch(() => []))].filter(q => q.trim());
  $("recent").hidden = list.length === 0;
  $("recent").innerHTML = "<span>Recent</span>" + list.map(q =>
    `<button type="button" data-search="${escapeHtml(q)}">${escapeHtml(shorten(q, 28))}</button>`).join("");
}

// ==================== 7 DASHBOARD ====================

const shownNumbers = {};          // the number that each counter shows now
let dashboardSeen = false;        // counters start when the cards are on screen

function countTo(id, target) {
  const start = shownNumbers[id] || 0;
  shownNumbers[id] = target;
  if (start === target || document.body.classList.contains("still")) { $(id).textContent = target; return; }
  const startTime = performance.now();
  function step(now) {
    if (shownNumbers[id] !== target) return;       // a newer value has started
    const t = Math.min((now - startTime) / 1200, 1);
    $(id).textContent = Math.round(start + (target - start) * (1 - Math.pow(1 - t, 3)));
    if (t < 1) requestAnimationFrame(step);
  }
  requestAnimationFrame(step);
}

function setSource(id, label, text, demo) {
  $(id).innerHTML = `<b>${label}.</b> ${text}`;
  $(id).classList.toggle("demo", demo);
}

function showStats() {
  if (!dashboardSeen) return;
  countTo("statDocs", documents.length);
  countTo("statSearches", searchCount);
  // The C++ API has no address for the keyword count yet, so this is ALWAYS a demo value.
  countTo("statWords", DEMO_KEYWORD_COUNT);
  setSource("sourceWords", "Demo value", "The C++ API does not send this number yet.", true);

  if (isDemo) {
    $("statStatus").textContent = "Offline";
    setSource("sourceDocs", "Demo value", "Sample documents, not your collection.", true);
    setSource("sourceSearches", "Demo searches", "Counted since you opened this page.", true);
    setSource("sourceStatus", "Demo mode", "The C++ server is not running.", true);
  } else {
    $("statStatus").textContent = documents.length > 0 ? "Ready" : "Empty";
    setSource("sourceDocs", "Live", "Counted by the C++ server.", false);
    setSource("sourceSearches", "Live", "Counted since you opened this page.", false);
    setSource("sourceStatus", "Live", "The C++ server is answering.", false);
  }

  // one small star for each document, one bar for each part of the hash table
  $("docStars").innerHTML = documents.slice(0, 40).map((d, i) =>
    `<i style="left:${(i * 61.8 + 4) % 94}%;top:${(i * 37 + 8) % 84}%;animation-delay:${-i * 0.4}s"></i>`).join("");
  const bars = new Array(14).fill(0);
  for (const word of new Set(documents.flatMap(d => getWords(d.title + " " + d.description))))
    bars[Math.floor(hashFunction(word) * bars.length / TABLE_SIZE)]++;
  const highest = Math.max(...bars, 1);
  $("keywordBars").innerHTML = bars.map(n => `<i style="height:${8 + 92 * n / highest}%"></i>`).join("");
}

// ==================== 8 HOW IT WORKS ====================
// Each step has an icon, a text and trace(): real values of the last search.

const STEPS = [
  { name: "Document Collection", file: "DocumentManager.h, FileHandler.h",
    icon: '<path d="M7 3h7l4 4v14H7z"/><path d="M14 3v4h4M10 12h5M10 16h5"/>',
    text: "The program reads documents.txt line by line and keeps every document in a vector. Each one waits in a queue to be indexed.",
    trace: () => [`<b>${documents.length}</b> documents loaded`] },
  { name: "Text Processing", file: "TextProcessor.h",
    icon: '<path d="M4 6h16M4 11h10M4 16h13"/><circle cx="19" cy="17" r="2.5"/>',
    text: "Capital letters become small, punctuation is removed, and common words such as \"the\" and \"of\" are skipped.",
    trace: s => [`"${escapeHtml(s.query)}" becomes <b>${s.keywords.map(escapeHtml).join(", ") || "nothing"}</b>`] },
  { name: "Hash Table / Inverted Index", file: "HashTable.h",
    icon: '<path d="M4 5h5v4H4zM4 15h5v4H4zM9 7h4M9 17h4"/><circle cx="16" cy="7" r="2.6"/><circle cx="16" cy="17" r="2.6"/>',
    text: "A hash function turns each keyword into a bucket number from 0 to 100. The bucket keeps a linked list of the documents that contain the word.",
    trace: s => s.keywords.slice(0, 4).map(word => `hash("${escapeHtml(word)}") = bucket <b>${hashFunction(word)}</b>`) },
  { name: "Keyword Searching", file: "SearchEngine.h",
    icon: '<circle cx="10.5" cy="10.5" r="6.5"/><path d="M15.5 15.5L21 21"/>',
    text: "The query goes through the same text processing. Then the engine opens the bucket of each keyword and reads its list of documents.",
    trace: s => [`<b>${s.total}</b> matching document${s.total === 1 ? "" : "s"} found`] },
  { name: "Relevance Scoring", file: "SearchEngine.h",
    icon: '<path d="M12 3l2.6 5.6 6 .8-4.4 4.2 1.1 6.1L12 16.7l-5.3 3 1.1-6.1L3.4 9.4l6-.8z"/>',
    text: "A keyword in the title gives 3 points, in the description 2, and in the content up to 3. The points become a percentage.",
    trace: s => s.results.length ? [`Best match: ${escapeHtml(s.results[0].title)}, <b>${s.results[0].score}%</b>`] : ["No document got a score"] },
  { name: "Result Sorting", file: "MergeSort.h, MaxHeap.h",
    icon: '<path d="M5 20V5M10 20V9M15 20v-7M20 20v-3"/>',
    text: "Merge sort puts the highest score first. If you ask for the Top 3, 5 or 10, a max heap picks them.",
    trace: s => s.results.length ? [`Sorted scores: <b>${s.results.slice(0, 8).map(r => r.score).join(", ")}</b>`] : ["Nothing to sort"] },
  { name: "Display Results", file: "WebServer.h, script.js",
    icon: '<rect x="3" y="4" width="18" height="13" rx="2"/><path d="M8 21h8M7 9h10M7 13h6"/>',
    text: "The C++ server sends the ranked list to the browser as JSON, and this page draws the cards.",
    trace: s => [`<b>${s.count}</b> result card${s.count === 1 ? "" : "s"} on the page`] }
];
let currentStep = 0;

function buildSteps() {
  $("flowSteps").innerHTML = STEPS.map((step, i) => `
    <li><button class="step" type="button" data-step="${i}" aria-pressed="false">
      <i><svg viewBox="0 0 24 24" aria-hidden="true">${step.icon}</svg></i><span>${i + 1}. ${step.name}</span></button></li>`).join("");
  $("flowSteps").addEventListener("click", event => {
    const button = event.target.closest(".step");
    if (button) showStep(Number(button.dataset.step));
  });
}

function showStep(number) {
  currentStep = number;
  const step = STEPS[number];
  document.querySelectorAll(".step").forEach((b, i) => b.setAttribute("aria-pressed", i === number));

  const needsSearch = number > 0;
  const lines = needsSearch && !lastSearch ? ["Search for something and its values appear here."] : step.trace(lastSearch);
  const title = needsSearch && lastSearch ? `In your search "${escapeHtml(shorten(lastSearch.query, 40))}"` : "In this engine";
  $("stepDetail").innerHTML = `
    <div><h3>${step.name}</h3><p>${step.text}</p><small>Code: ${step.file}</small></div>
    <div class="trace"><h4>${title}${isDemo ? " (demo data)" : ""}</h4><ul>${lines.map(line => `<li>${line}</li>`).join("")}</ul></div>`;
}

// Draws a soft curve through the middle of all the step icons
function drawFlowLine() {
  const box = $("flow").getBoundingClientRect();
  const points = [...document.querySelectorAll(".step i")].map(icon => {
    const r = icon.getBoundingClientRect();
    return { x: r.left - box.left + r.width / 2, y: r.top - box.top + r.height / 2 };
  });
  let path = `M${points[0].x} ${points[0].y}`;
  for (let i = 1; i < points.length; i++) {
    const a = points[i - 1], b = points[i], middle = (a.x + b.x) / 2;
    path += ` C${middle} ${a.y} ${middle} ${b.y} ${b.x} ${b.y}`;
  }
  $("flowLines").innerHTML = `<path d="${path}"/><path class="pulse" d="${path}" pathLength="100"/>`;
}

// ==================== 9 DOCUMENT CONSTELLATION ====================

const STAR_COLORS = ["#5b8cff", "#a07bff", "#cf6bff", "#4fd8f5"];
let links = [];                   // { a, b, words }: two documents and their shared words
let pickedStar = 0;

function buildMap() {
  // Two documents are linked if a word is in both
  const wordSets = documents.map(d => new Set(getWords(d.title + " " + d.description)));
  links = [];
  for (let a = 0; a < documents.length; a++)
    for (let b = a + 1; b < documents.length; b++) {
      const words = [...wordSets[a]].filter(word => wordSets[b].has(word));
      if (words.length > 0) links.push({ a, b, words });
    }

  // The offsets come from the index, so the map looks the same every time
  $("mapStars").innerHTML = documents.map((d, i) => {
    const linkCount = links.filter(l => l.a === i || l.b === i).length;
    return `<button class="star" type="button" data-star="${i}" aria-pressed="false" style="--glow:${STAR_COLORS[i % 4]};
      --size:${12 + Math.min(linkCount, 8) * 1.5}px;--x:${Math.sin(i * 2.4) * 16}px;--y:${Math.cos(i * 3.7) * 18}px"><i></i>${escapeHtml(shorten(d.title, 40))}</button>`;
  }).join("");
  drawMapLines();
  pickStar(Math.min(pickedStar, documents.length - 1));
}

function drawMapLines() {
  const box = $("map").getBoundingClientRect();
  // the middle of each glowing dot
  const points = [...document.querySelectorAll(".star i")].map(dot => {
    const r = dot.getBoundingClientRect();
    return { x: r.left - box.left + r.width / 2, y: r.top - box.top + r.height / 2 };
  });
  $("mapLines").innerHTML = links.map(l =>
    `<line x1="${points[l.a].x}" y1="${points[l.a].y}" x2="${points[l.b].x}" y2="${points[l.b].y}"/>`).join("");
  if (points.length > 0) lightStar(pickedStar);
}

// Lights the lines and the neighbours of one star
function lightStar(number) {
  const near = new Set();
  const lines = $("mapLines").children;
  links.forEach((l, i) => {
    const on = l.a === number || l.b === number;
    if (on) near.add(l.a === number ? l.b : l.a);
    lines[i].classList.toggle("on", on);
  });
  document.querySelectorAll(".star").forEach((star, i) => star.classList.toggle("near", near.has(i)));
  $("map").classList.add("picking");
  return near.size;
}

function pickStar(number) {
  const doc = documents[number];
  if (!doc) { $("mapDetail").innerHTML = "<p>No documents yet. Add the first one.</p>"; return; }
  pickedStar = number;
  document.querySelectorAll(".star").forEach((star, i) => star.setAttribute("aria-pressed", i === number));
  const near = lightStar(number);
  $("mapDetail").innerHTML = `
    <div><h3>${escapeHtml(doc.title)}</h3><p>${escapeHtml(shorten(doc.description, 200))}</p>
      <p>Document ${doc.id}, linked to ${plural(near, "other document")}${isDemo ? " (demo data)" : ""}</p></div>
    <nav aria-label="Document actions"><button class="button" type="button" data-search="${escapeHtml(doc.title)}">Search this topic</button>
      <a class="button quiet" href="${escapeHtml(safeUrl(doc.url))}" target="_blank" rel="noopener">Open page</a></nav>`;
}

$("mapStars").addEventListener("click", event => {
  const star = event.target.closest(".star");
  if (star) pickStar(Number(star.dataset.star));
});
$("mapStars").addEventListener("mouseover", event => {
  const star = event.target.closest(".star");
  if (star) lightStar(Number(star.dataset.star));
});
$("mapStars").addEventListener("mouseleave", () => lightStar(pickedStar));

// ==================== 10 ADD DOCUMENT, MENU, SMALL THINGS ====================

let toastTimer = null;
function showToast(text) {
  $("toast").textContent = text;
  $("toast").classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => $("toast").classList.remove("show"), 3500);
}

document.querySelectorAll("[data-add]").forEach(button => button.addEventListener("click", () => {
  $("addMessage").textContent = "";
  closeMenu();
  $("addModal").showModal();
}));
$("addCancel").addEventListener("click", () => $("addModal").close());

$("addForm").addEventListener("submit", async event => {
  event.preventDefault();
  const submitButton = $("addForm").querySelector("[type=submit]");
  submitButton.disabled = true;                    // no double click = no double document
  try {
    const answer = await api.add(new FormData($("addForm")));
    if (answer.success) {
      documents = await api.documents();
      pickedStar = documents.findIndex(d => d.id === answer.id);
      $("addForm").reset();
      $("addModal").close();
      buildMap();
      showStats();
      showStep(currentStep);
      $("documents").scrollIntoView();
      showToast(`Document ${answer.id} added and indexed.`);
    } else {
      $("addMessage").textContent = answer.message;
    }
  } catch (error) {
    $("addMessage").textContent = "Could not reach the C++ server.";
  }
  submitButton.disabled = false;
});

function closeMenu() {
  $("navLinks").classList.remove("open");
  $("menuButton").setAttribute("aria-expanded", "false");
}
$("menuButton").addEventListener("click", () => {
  const open = $("navLinks").classList.toggle("open");
  $("menuButton").setAttribute("aria-expanded", open);
});
$("navLinks").addEventListener("click", event => { if (event.target.closest("a")) closeMenu(); });

// Press "/" anywhere to jump to the search box
document.addEventListener("keydown", event => {
  if (event.key === "/" && !event.target.matches("input, textarea") && !$("addModal").open) {
    event.preventDefault();
    queryInput.focus();
    queryInput.select();
  }
});

// Voice search. Only Chrome and Edge have it, and it needs internet.
const Speech = window.SpeechRecognition || window.webkitSpeechRecognition;
if (Speech) {
  const speech = new Speech();
  const button = $("voiceButton");
  speech.lang = "en-US";
  button.hidden = false;
  button.addEventListener("click", () => {
    if (button.classList.contains("listening")) { speech.stop(); return; }
    speech.start();
    button.classList.add("listening");
    showToast("Listening. Say a keyword.");
  });
  speech.addEventListener("result", event => startSearch(event.results[0][0].transcript));
  speech.addEventListener("end", () => button.classList.remove("listening"));
  speech.addEventListener("error", event => {
    if (event.error !== "aborted")
      showToast(event.error === "not-allowed" ? "Allow the microphone to use voice search." : "Voice search did not work. Please type instead.");
  });
}

function watchScroll() {
  // Sections fade in once
  const fadeIn = new IntersectionObserver(entries => entries.forEach(entry => {
    if (!entry.isIntersecting) return;
    entry.target.classList.add("seen");
    fadeIn.unobserve(entry.target);
    if (entry.target.classList.contains("stat") && !dashboardSeen) { dashboardSeen = true; showStats(); }
  }), { rootMargin: "0px 0px -8% 0px" });
  document.querySelectorAll(".reveal").forEach(element => fadeIn.observe(element));

  // The menu shows which section is on screen
  const current = new IntersectionObserver(entries => entries.forEach(entry => {
    const link = document.querySelector(`.nav-links a[href="#${entry.target.id}"]`);
    if (link) link.classList.toggle("current", entry.isIntersecting);
  }), { rootMargin: "-45% 0px -50% 0px" });
  document.querySelectorAll(".section").forEach(section => current.observe(section));

  const solidNav = () => {
    $("nav").classList.toggle("solid", window.scrollY > 30);
    $("nebula").classList.toggle("dim", window.scrollY > innerHeight * 0.45);   // easier to read
  };
  window.addEventListener("scroll", solidNav, { passive: true });
  solidNav();
}

// ==================== 11 SPACE GRAPHICS ====================
//   nebula     colour clouds, drawn ONE time with WebGL, then moved by CSS
//   sky        stars and slowly floating particles (2D canvas)
//   galaxy     spiral galaxy made of points (WebGL)
//   searchDust particles that travel around the search bar (2D canvas)
// If WebGL is missing, the CSS gradients stay as the background.

let warp = 0;                     // 1 after a search starts, then falls back to 0
let dustEnergy = 0;               // 1 after a key press, then falls back to 0
const COLORS = ["#6be6ff", "#5b8cff", "#a07bff", "#cf6bff", "#f3f0ff"];
const random = (min, max) => min + Math.random() * (max - min);
// Random number near 0: most values are small, a few are big
const spread = () => (Math.random() + Math.random() + Math.random() - 1.5) / 1.5;

// Compiles a vertex + fragment shader pair (small programs for the graphics card)
function makeProgram(gl, vertexCode, fragmentCode) {
  const program = gl.createProgram();
  for (const [type, code] of [[gl.VERTEX_SHADER, vertexCode], [gl.FRAGMENT_SHADER, fragmentCode]]) {
    const shader = gl.createShader(type);
    gl.shaderSource(shader, code);
    gl.compileShader(shader);
    gl.attachShader(program, shader);
  }
  gl.linkProgram(program);
  gl.useProgram(program);
  return program;
}

function drawNebula() {
  const canvas = $("nebula");
  const gl = canvas.getContext("webgl");
  if (!gl) return;
  canvas.width = 640;                              // small is enough, clouds are soft
  canvas.height = 400;
  gl.viewport(0, 0, 640, 400);
  const program = makeProgram(gl,
    "attribute vec2 p; void main() { gl_Position = vec4(p, 0.0, 1.0); }",
    `precision highp float;
    float random(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
    float noise(vec2 p) {
      vec2 i = floor(p), f = fract(p);
      f = f * f * (3.0 - 2.0 * f);
      return mix(mix(random(i), random(i + vec2(1, 0)), f.x), mix(random(i + vec2(0, 1)), random(i + vec2(1, 1)), f.x), f.y);
    }
    // noise added at 6 sizes = cloud
    float cloud(vec2 p) {
      float sum = 0.0, size = 0.5;
      for (int i = 0; i < 6; i++) { sum += size * noise(p); p = p * 2.03 + vec2(17.0, 9.2); size *= 0.5; }
      return sum;
    }
    void main() {
      vec2 p = gl_FragCoord.xy / 400.0 * 2.3;
      vec2 bend = vec2(cloud(p + 3.1), cloud(p + 8.7));
      float a = cloud(p + bend * 2.2);
      float b = cloud(p * 1.2 - bend * 1.8 + 20.0);
      float c = cloud(p * 0.7 + bend + 40.0);
      vec3 color = vec3(0.016, 0.020, 0.055);
      color += vec3(0.10, 0.20, 0.75) * smoothstep(0.42, 0.85, a) * 0.80;
      color += vec3(0.38, 0.12, 0.78) * smoothstep(0.52, 0.92, b) * 0.62;
      color += vec3(0.05, 0.52, 0.66) * smoothstep(0.46, 0.85, c) * a * 0.90;
      color += vec3(0.75, 0.20, 0.70) * smoothstep(0.52, 0.75, a * b * 2.0) * 0.16;
      color *= 0.45 + 0.75 * smoothstep(0.25, 0.65, cloud(p * 2.4 + bend * 3.0));   // dark dust lanes
      gl_FragColor = vec4(color, 1.0);
    }`);
  gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW);
  const place = gl.getAttribLocation(program, "p");
  gl.enableVertexAttribArray(place);
  gl.vertexAttribPointer(place, 2, gl.FLOAT, false, 0, 0);
  gl.drawArrays(gl.TRIANGLES, 0, 3);
}

// A soft glowing dot for each colour, painted once and then copied
const glowDots = COLORS.map(color => {
  const dot = document.createElement("canvas");
  dot.width = dot.height = 32;
  const c = dot.getContext("2d");
  const glow = c.createRadialGradient(16, 16, 0, 16, 16, 16);
  glow.addColorStop(0, "#fff");
  glow.addColorStop(0.16, color);
  glow.addColorStop(0.4, color + "44");
  glow.addColorStop(1, color + "00");
  c.fillStyle = glow;
  c.fillRect(0, 0, 32, 32);
  return dot;
});

const sky = {
  canvas: $("sky"), context: $("sky").getContext("2d"), still: document.createElement("canvas"), floating: [],
  resize() {
    const w = this.canvas.width = this.still.width = innerWidth;
    const h = this.canvas.height = this.still.height = innerHeight;
    const c = this.still.getContext("2d");
    for (let i = 0; i < w * h / 2600; i++) {       // stars that never move, painted once
      c.globalAlpha = random(0.15, 0.9);
      c.fillStyle = COLORS[Math.floor(random(0, 5))];
      const size = Math.random() < 0.06 ? 2 : 1;
      c.fillRect(random(0, w), random(0, h), size, size);
    }
    this.floating = Array.from({ length: Math.min(60, w / 20) }, () => ({
      x: random(0, w), y: random(0, h), size: random(5, 17), dx: random(-7, 7), dy: random(-12, -3),
      dot: glowDots[Math.floor(random(0, 5))], phase: random(0, 6)
    }));
  },
  draw(time, delta) {
    const c = this.context, w = this.canvas.width, h = this.canvas.height;
    c.globalAlpha = 1;
    c.clearRect(0, 0, w, h);
    c.drawImage(this.still, 0, 0);
    for (const p of this.floating) {
      p.x = (p.x + p.dx * delta + w) % w;
      p.y = (p.y + p.dy * delta + h) % h;
      c.globalAlpha = 0.45 + 0.35 * Math.sin(time * 1.2 + p.phase);
      c.drawImage(p.dot, p.x, p.y, p.size, p.size);
    }
  }
};

const searchDust = {
  canvas: $("searchDust"), context: $("searchDust").getContext("2d"), dots: [],
  resize() {
    this.canvas.width = this.canvas.clientWidth;
    this.canvas.height = this.canvas.clientHeight;
    const count = innerWidth < 600 ? 60 : 130;
    this.dots = Array.from({ length: count }, () => ({
      place: Math.random(), speed: random(0.012, 0.04), distance: Math.abs(spread()) * 62, size: random(4, 15),
      dot: glowDots[Math.floor(random(0, 5))], phase: random(0, 6)
    }));
  },
  // A point on the edge of the search bar. place 0..1 = one full trip around.
  edge(place, w, h) {
    const r = h / 2, side = w - h, curve = Math.PI * r;
    let s = place * 2 * (side + curve);
    if (s < side) return [r + s, 0, 0, -1];
    s -= side;
    if (s < curve) { const a = s / r - Math.PI / 2; return [w - r + Math.cos(a) * r, r + Math.sin(a) * r, Math.cos(a), Math.sin(a)]; }
    s -= curve;
    if (s < side) return [w - r - s, h, 0, 1];
    const a = (s - side) / r + Math.PI / 2;
    return [r + Math.cos(a) * r, r + Math.sin(a) * r, Math.cos(a), Math.sin(a)];
  },
  draw(time, delta) {
    const c = this.context, margin = 90;
    const w = this.canvas.width - 2 * margin, h = this.canvas.height - 2 * margin;
    c.clearRect(0, 0, this.canvas.width, this.canvas.height);
    c.globalCompositeOperation = "lighter";
    for (const p of this.dots) {
      p.place = (p.place + p.speed * delta * (1 + dustEnergy * 2 + warp * 9)) % 1;
      const [x, y, outX, outY] = this.edge(p.place, w, h);
      const far = 5 + p.distance * (1 + 0.25 * Math.sin(time + p.phase)) * (1 + dustEnergy * 0.2);
      const size = p.size * (1 + dustEnergy * 0.35);
      c.globalAlpha = (0.55 + 0.4 * Math.sin(time * 1.7 + p.phase)) * (1 - p.distance / 80);
      c.drawImage(p.dot, margin + x + outX * far - size / 2, margin + y + outY * far - size / 2, size, size);
    }
  }
};

const galaxy = {
  canvas: $("galaxy"), gl: null, count: 0, turn: 0, mouseX: 0, mouseY: 0,
  start() {
    const gl = this.gl = this.canvas.getContext("webgl", { antialias: false, premultipliedAlpha: true });
    if (!gl) return;
    const program = makeProgram(gl,
      `attribute vec3 place; attribute vec4 look;    // look = red, green, blue, size
      uniform float turn, scale, aspect; uniform vec2 mouse;
      varying vec3 color; varying float soft;
      void main() {
        float s = sin(turn), c = cos(turn);
        vec3 p = vec3(place.x * c - place.z * s, place.y, place.x * s + place.z * c);
        float tilt = 0.40 + mouse.y * 0.10;                       // look from above, at an angle
        p = vec3(p.x, p.y * cos(tilt) + p.z * sin(tilt), p.z * cos(tilt) - p.y * sin(tilt));
        float roll = -0.20 + mouse.x * 0.06;
        p.xy = vec2(p.x * cos(roll) - p.y * sin(roll), p.x * sin(roll) + p.y * cos(roll));
        float depth = 2.6 + p.z;
        float zoom = max(1.0, 1.35 / aspect);                     // bigger on tall phone screens
        gl_Position = vec4(p.x * 3.3 * zoom / depth / aspect, p.y * 3.3 * zoom / depth - 0.24, 0.0, 1.0);
        gl_PointSize = max(look.w * scale * 2.6 / depth, 1.0);
        color = look.rgb; soft = step(20.0, look.w);
      }`,
      `precision mediump float;
      varying vec3 color; varying float soft; uniform float bright;
      void main() {
        float d = length(gl_PointCoord - 0.5) * 2.0;
        float glow = max(0.0, 1.0 - d);
        glow = mix(glow * glow * 1.4, glow * glow * 0.075, soft);  // small star or big mist
        gl_FragColor = vec4(color * glow * bright, glow * 0.35);
      }`);
    const data = this.makeStars(innerWidth < 700 ? 9000 : 20000);
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
    gl.bufferData(gl.ARRAY_BUFFER, new Float32Array(data), gl.STATIC_DRAW);
    const place = gl.getAttribLocation(program, "place"), look = gl.getAttribLocation(program, "look");
    gl.enableVertexAttribArray(place);
    gl.vertexAttribPointer(place, 3, gl.FLOAT, false, 28, 0);
    gl.enableVertexAttribArray(look);
    gl.vertexAttribPointer(look, 4, gl.FLOAT, false, 28, 12);
    gl.enable(gl.BLEND);
    gl.blendFunc(gl.ONE, gl.ONE);                  // light is added, so crowded places glow
    this.uniform = {};
    for (const name of ["turn", "scale", "aspect", "mouse", "bright"]) this.uniform[name] = gl.getUniformLocation(program, name);
    this.count = data.length / 7;
  },
  // Each star has 7 numbers: x, y, z, red, green, blue, size
  makeStars(total) {
    const data = [];
    const core = [1.0, 0.86, 0.98], violet = [0.62, 0.42, 1.0], blue = [0.30, 0.52, 1.0], cyan = [0.36, 0.90, 1.0], pink = [1.0, 0.36, 0.86];
    const mix = (a, b, t) => a.map((v, i) => v + (b[i] - v) * t);
    for (let i = 0; i < total; i++) {
      const isMist = i % 45 === 0;
      const isCore = Math.random() < 0.2;
      const radius = isCore ? Math.abs(spread()) * 0.34 : 0.1 + Math.pow(Math.random(), 0.75) * 1.35;
      const arm = Math.floor(random(0, 4)) * Math.PI / 2;           // four arms
      const angle = isCore ? random(0, 6.283) : arm + Math.log(radius + 0.12) * 2.7 + spread() * (0.62 - radius * 0.16);
      const height = spread() * (isCore ? 0.16 * (1 - radius * 2) : 0.045);
      let color = mix(core, violet, Math.min(radius * 2.4, 1));
      if (radius > 0.4) color = mix(violet, Math.random() < 0.35 ? cyan : blue, Math.min((radius - 0.4) * 1.7, 1));
      if (!isCore && Math.random() < 0.05) color = pink;
      const light = random(0.3, 1) * (radius > 1.1 ? 0.6 : 1);
      const size = isMist ? random(60, 130) : (Math.random() < 0.025 ? random(7, 13) : random(1.8, 4.4));
      data.push(Math.cos(angle) * radius, height, Math.sin(angle) * radius, ...color.map(v => v * light), size);
    }
    return data;
  },
  resize() {
    const sharp = Math.min(devicePixelRatio || 1, 1.5);
    this.canvas.width = this.canvas.clientWidth * sharp;
    this.canvas.height = this.canvas.clientHeight * sharp;
  },
  draw(delta) {
    const gl = this.gl;
    if (!gl || gl.isContextLost()) return;
    this.turn += delta * (0.035 + warp * 0.9);
    const w = this.canvas.width, h = this.canvas.height;
    gl.viewport(0, 0, w, h);
    gl.clearColor(0, 0, 0, 0);
    gl.clear(gl.COLOR_BUFFER_BIT);
    gl.uniform1f(this.uniform.turn, this.turn);
    gl.uniform1f(this.uniform.scale, h / 900);
    gl.uniform1f(this.uniform.aspect, w / h);
    gl.uniform1f(this.uniform.bright, 1.1 + warp * 0.5);
    gl.uniform2f(this.uniform.mouse, this.mouseX, this.mouseY);
    gl.drawArrays(gl.POINTS, 0, this.count);
  }
};

let lastTime = 0;
let frameRequest = 0;
let slowFrames = 0;

function drawSpace(now) {
  const seconds = now / 1000;
  const realDelta = seconds - lastTime;
  const delta = Math.min(realDelta, 0.05);
  lastTime = seconds;
  warp = Math.max(0, warp - delta * 0.9);
  dustEnergy = Math.max(0, dustEnergy - delta * 1.5);

  sky.draw(seconds, delta);
  if (window.scrollY < innerHeight) {              // the hero is on screen
    galaxy.draw(delta);
    searchDust.draw(seconds, delta);
  }

  // Slow computer: draw fewer galaxy stars instead of a slow page
  if (realDelta > 0.04 && realDelta < 0.5) slowFrames++;
  else slowFrames = Math.max(0, slowFrames - 1);
  if (slowFrames > 40 && galaxy.count > 5000) { galaxy.count = Math.floor(galaxy.count / 2); slowFrames = 0; }

  if (!document.body.classList.contains("still")) frameRequest = requestAnimationFrame(drawSpace);
}

function setMotion(on) {
  document.body.classList.toggle("still", !on);
  $("motionButton").setAttribute("aria-pressed", !on);
  const label = on ? "Pause animations" : "Play animations";
  $("motionButton").setAttribute("aria-label", label);
  $("motionButton").title = label;
  cancelAnimationFrame(frameRequest);
  frameRequest = requestAnimationFrame(drawSpace);  // when still, this draws one picture
}
$("motionButton").addEventListener("click", () => setMotion(document.body.classList.contains("still")));

window.addEventListener("mousemove", event => {
  galaxy.mouseX = event.clientX / innerWidth - 0.5;
  galaxy.mouseY = event.clientY / innerHeight - 0.5;
}, { passive: true });

function resizeAll() {
  sky.resize();
  galaxy.resize();
  searchDust.resize();
  drawFlowLine();
  drawMapLines();
  if (document.body.classList.contains("still")) setMotion(false);
}

// ==================== 12 START ====================

async function startPage() {
  document.body.classList.add("js");
  buildSteps();
  drawNebula();
  galaxy.start();
  resizeAll();
  setMotion(!matchMedia("(prefers-reduced-motion: reduce)").matches);

  await connect();
  buildMap();
  showStep(0);
  watchScroll();
  loadRecent();
  openFromAddress();
  if (location.hash.length > 1) document.querySelector(location.hash)?.scrollIntoView();

  // Draw the lines again if the page changes size, and when the fonts are ready
  let resizeTimer = null;
  window.addEventListener("resize", () => { clearTimeout(resizeTimer); resizeTimer = setTimeout(resizeAll, 150); });
  document.fonts?.ready.then(() => { drawFlowLine(); drawMapLines(); });
}
startPage();
