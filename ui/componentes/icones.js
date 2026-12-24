// Ícones: um traço só, na cor do texto.
const TRACOS = {
  palco: "M4 5h16v11H4zM9 20h6M11 8.2l3.6 2.3-3.6 2.3z",
  timbre: "M6 4v6M6 14v6M12 4v2M12 10v10M18 4v9M18 17v3M4 12h4M10 8h4M16 15h4",
  loops: "M17 3l3 3-3 3M4 11V9a3 3 0 0 1 3-3h13M7 21l-3-3 3-3M20 13v2a3 3 0 0 1-3 3H4",
  ritmo: "M4 5h4v4H4zM10 5h4v4h-4zM16 5h4v4h-4zM4 15h4v4H4zM10 15h4v4h-4zM16 15h4v4h-4z",
  voz: "M12 3a3 3 0 0 0-3 3v5a3 3 0 0 0 6 0V6a3 3 0 0 0-3-3zM6 11a6 6 0 0 0 12 0M12 17v4",
  presets: "M4 4h7v7H4zM13 4h7v7h-7zM4 13h7v7H4zM13 13h7v7h-7z",
  biblioteca: "M5 4v16M9 4v16M13 5l5 15",
  estudio: "M3 6h9M7 12h12M5 18h8",
  ajustes: "M12 9a3 3 0 1 0 0 6 3 3 0 0 0 0-6zM12 3v3M12 18v3M3 12h3M18 12h3M5.6 5.6l2.1 2.1M16.3 16.3l2.1 2.1M18.4 5.6l-2.1 2.1M7.7 16.3l-2.1 2.1",
  ajuda: "M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18zM9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .8-1 1.7M12 17h.01",
  mais: "M5 12h.01M12 12h.01M19 12h.01",
  anterior: "M14 6l-6 6 6 6", proximo: "M10 6l6 6-6 6", subir: "M6 15l6-6 6 6", descer: "M6 9l6 6 6-6",
  tocar: "M8 5l11 7-11 7z", parar: "M7 7h10v10H7z", desfazer: "M8 5L4 9l4 4M4 9h10a6 6 0 0 1 0 12h-3",
  editar: "M4 20l1-4L16 5l3 3L8 19zM14 7l3 3",
  buscar: "M11 18a7 7 0 1 0 0-14 7 7 0 0 0 0 14zM16.5 16.5L21 21",
  estrela: "M12 4l2.5 5.2 5.7.8-4.1 4 1 5.600-5.100-2.700-5.100 2.700 1-5.600-4.100-4 5.700-.8z",
  somar: "M6 12h12M12 6v12", tirar: "M6 12h12", fechar: "M6 6l12 12M18 6L6 18"
};
export const icone = (nome, e) => `<svg class="ic ic-${nome}" viewBox="0 0 24 24" aria-hidden="true"${e ? ` data-e="${e}"` : ""}><path d="${TRACOS[nome]}"/></svg>`;
export const trocarIcone = (svg, nome) => svg.firstElementChild.setAttribute("d", TRACOS[nome]);
// a marca: ligar que fecha um loop
export const marca = `<svg class="simbolo" viewBox="0 0 100 100" aria-hidden="true"><path class="aro" d="M66 22A33 33 0 1 1 34 22"/><path class="haste" d="M50 10V44"/></svg>`;
