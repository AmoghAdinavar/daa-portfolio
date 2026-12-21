/* DAA Portfolio - Classic Interactive Script (js/script.js) */
document.addEventListener("DOMContentLoaded", function () {
  var BREAKPOINTS = [1050, 900, 600];
  var queries = {};
  BREAKPOINTS.forEach(function (bp) { queries[bp] = window.matchMedia("(max-width: " + bp + "px)"); });
  function isMobile() { return queries[900].matches; }

  function join(a, b) {
    if (!b) return a;
    return a.replace(/;?\s*$/, ";") + " " + b;
  }
  function render(el) {
    var d = el.dataset;
    var css = el._base;
    BREAKPOINTS.forEach(function (bp) {
      var v = d["styleMax" + bp];
      if (v && queries[bp].matches) css = join(css, v);
    });
    if (el._open && d.styleOpen) css = join(css, d.styleOpen);
    if (el._hover && d.styleHover) css = join(css, d.styleHover);
    el.style.cssText = css;
  }

  var styled = Array.prototype.slice.call(document.querySelectorAll(
    "[data-style-hover],[data-style-open],[data-style-max1050],[data-style-max900],[data-style-max600]"));
  styled.forEach(function (el) {
    el._base = el.getAttribute("style") || "";
    el._hover = false;
    el._open = false;
    if (el.dataset.styleHover) {
      var on = function () { el._hover = true; render(el); };
      var off = function () { el._hover = false; render(el); };
      el.addEventListener("mouseenter", on);
      el.addEventListener("mouseleave", off);
      if (/^(A|BUTTON|INPUT)$/.test(el.tagName)) {
        el.addEventListener("focus", on);
        el.addEventListener("blur", off);
      }
    }
    render(el);
  });
  function renderAll() { styled.forEach(render); syncAllDropdowns(); }
  BREAKPOINTS.forEach(function (bp) {
    if (queries[bp].addEventListener) queries[bp].addEventListener("change", renderAll);
    else queries[bp].addListener(renderAll);
  });
  function setOpen(el, open) { if (el) { el._open = open; render(el); } }

  var nav = document.querySelector("[data-nav]");
  var navToggle = document.querySelector("[data-nav-toggle]");
  var navMenu = document.getElementById("nav-menu");
  if (navToggle && navMenu) {
    navToggle.addEventListener("click", function () {
      var isOpen = !navMenu._open;
      setOpen(navMenu, isOpen);
      navToggle.setAttribute("aria-expanded", String(isOpen));
    });
  }

  var dropdowns = Array.prototype.slice.call(document.querySelectorAll("[data-dropdown]"));
  function submenuOf(li) {
    for (var i = 0; i < li.children.length; i++) {
      if (li.children[i].hasAttribute("data-submenu")) return li.children[i];
    }
    return null;
  }
  function syncDropdown(li) {
    var open = !!li._click || (!isMobile() && (!!li._hover || !!li._focus));
    setOpen(submenuOf(li), open);
  }
  function syncAllDropdowns() { dropdowns.forEach(syncDropdown); }

  dropdowns.forEach(function (li) {
    li.addEventListener("mouseenter", function () { li._hover = true; syncDropdown(li); });
    li.addEventListener("mouseleave", function () { li._hover = false; syncDropdown(li); });
    li.addEventListener("focusin", function () { li._focus = true; syncDropdown(li); });
    li.addEventListener("focusout", function (e) {
      if (!e.relatedTarget || !li.contains(e.relatedTarget)) { li._focus = false; syncDropdown(li); }
    });
  });

  document.querySelectorAll("[data-submenu-toggle]").forEach(function (button) {
    button.addEventListener("click", function (event) {
      event.stopPropagation();
      var item = button.closest("li");
      item._click = !item._click;
      button.setAttribute("aria-expanded", String(item._click));
      syncDropdown(item);
    });
  });

  function closeAllMenus() {
    dropdowns.forEach(function (li) { li._click = false; li._focus = false; syncDropdown(li); });
    document.querySelectorAll("[data-submenu-toggle]").forEach(function (b) { b.setAttribute("aria-expanded", "false"); });
  }
  document.addEventListener("click", function (event) {
    if (!event.target.closest("[data-nav]")) closeAllMenus();
  });
  document.addEventListener("keydown", function (event) {
    if (event.key === "Escape") {
      if (nav && nav.contains(document.activeElement)) document.activeElement.blur();
      closeAllMenus();
      if (navMenu && navToggle) { setOpen(navMenu, false); navToggle.setAttribute("aria-expanded", "false"); }
    }
  });

  var searchToggle = document.querySelector("[data-search-toggle]");
  var searchPanel = document.querySelector("[data-search-panel]");
  var searchInput = document.getElementById("site-search-input");
  if (searchToggle && searchPanel) {
    searchToggle.addEventListener("click", function () {
      var isOpen = !searchPanel._open;
      setOpen(searchPanel, isOpen);
      searchToggle.setAttribute("aria-expanded", String(isOpen));
      if (isOpen && searchInput) searchInput.focus();
    });
  }
  if (searchPanel && searchInput) {
    searchPanel.addEventListener("submit", function (event) {
      event.preventDefault();
      var q = searchInput.value.trim().toLowerCase();
      if (!q) return;
      var links = Array.from(document.querySelectorAll("a[href]"));
      var match = links.find(function (a) { return a.textContent.toLowerCase().includes(q); });
      if (match) window.location.href = match.href;
      else {
        searchInput.setCustomValidity("No matching portfolio page found.");
        searchInput.reportValidity();
        searchInput.setCustomValidity("");
      }
    });
  }

  var yearSpan = document.getElementById("year");
  if (yearSpan) yearSpan.textContent = new Date().getFullYear();
});

function copyCodeBlock(btn) {
  var wrap = btn.closest("[data-code-wrap]");
  if (!wrap) return;
  var code = wrap.querySelector("pre code").innerText;
  if (navigator.clipboard && navigator.clipboard.writeText) {
    navigator.clipboard.writeText(code).then(function () {
      btn.textContent = "Copied";
      setTimeout(function () { btn.textContent = "Copy Code"; }, 1600);
    }).catch(function () { fallbackCopy(code, btn); });
  } else { fallbackCopy(code, btn); }
}
function fallbackCopy(text, btn) {
  var ta = document.createElement("textarea");
  ta.value = text; document.body.appendChild(ta); ta.select();
  try { document.execCommand("copy"); btn.textContent = "Copied"; setTimeout(function () { btn.textContent = "Copy Code"; }, 1600); }
  catch (e) { btn.textContent = "Select & Copy"; }
  document.body.removeChild(ta);
}
