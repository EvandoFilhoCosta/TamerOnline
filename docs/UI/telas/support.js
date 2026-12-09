/* Project-owned minimal reader for the supplied canvas references.
 * The original support.js was absent from files and Git history. This is not that runtime.
 * Supports DCLogic state, sc-if/sc-for, value interpolation and event callbacks used by CharCreate.
 * Does not change the supplied artwork or claim pixel equivalence with the original canvas renderer.
 */
(() => {
  "use strict";
  class DCLogic {
    constructor(props) { this.props = props; this.state = {}; }
    setState(patch) { this.state = Object.assign({}, this.state, patch); if (this.redraw) this.redraw(); }
  }
  const value = (expression, scope) => {
    const key = expression.trim().replace(/^\{\{\s*|\s*\}\}$/g, "");
    if (key === "true") return true;
    if (key === "false") return false;
    if (/^-?\d+(\.\d+)?$/.test(key)) return Number(key);
    return key.split(".").reduce((object, part) =>
      ["__proto__", "prototype", "constructor"].includes(part) ? undefined : object?.[part], scope);
  };
  const substitute = (text, scope) => text.replace(/\{\{([^}]+)\}\}/g, (_, key) => value(key, scope) ?? "");
  function render(node, scope) {
    if (node.nodeType === Node.TEXT_NODE) return document.createTextNode(substitute(node.textContent, scope));
    if (node.nodeType !== Node.ELEMENT_NODE) return node.cloneNode();
    const fragment = document.createDocumentFragment();
    if (node.localName === "sc-if") {
      if (value(node.getAttribute("value"), scope)) for (const child of node.childNodes) fragment.append(render(child, scope));
      return fragment;
    }
    if (node.localName === "sc-for") {
      for (const item of value(node.getAttribute("list"), scope) || []) {
        const nested = Object.assign({}, scope, { [node.getAttribute("as")]: item });
        for (const child of node.childNodes) fragment.append(render(child, nested));
      }
      return fragment;
    }
    const copy = node.cloneNode(false);
    for (const attribute of [...copy.attributes]) {
      if (/^on/i.test(attribute.name) && attribute.value.includes("{{")) {
        copy.removeAttribute(attribute.name);
        const callback = value(attribute.value, scope);
        if (typeof callback === "function") copy.addEventListener(attribute.name.slice(2).toLowerCase(), callback);
      } else copy.setAttribute(attribute.name, substitute(attribute.value, scope));
    }
    for (const child of node.childNodes) copy.append(render(child, scope));
    return copy;
  }
  window.addEventListener("DOMContentLoaded", () => {
    for (const host of document.querySelectorAll("x-dc")) {
      const script = document.querySelector('script[data-dc-script]');
      if (!script) continue;
      for (const helmet of host.querySelectorAll("helmet")) { document.head.append(...helmet.childNodes); helmet.remove(); }
      const template = [...host.childNodes].map(node => node.cloneNode(true));
      try {
        // Only the accompanying user-supplied reference script is evaluated, never remote content.
        const Component = new Function("DCLogic", script.textContent + "\nreturn Component;")(DCLogic);
        const component = new Component(JSON.parse(script.dataset.props || "{}"));
        component.redraw = () => host.replaceChildren(...template.map(node => render(node, component.renderVals())));
        component.redraw();
        host.dataset.supportRuntime = "poket-minimal-reconstruction";
      } catch (error) { host.dataset.supportError = error.message; console.error("Reference runtime:", error); }
    }
  });
})();
