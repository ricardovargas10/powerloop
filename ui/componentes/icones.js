// Ícones: um traço só, na cor do texto. Tocar e pausar são cheios (pecas.css): precisam ser vistos de longe.
const TRACOS = {
  palco: "M4 5h16v11H4zM9 20h6M11 8.2l3.6 2.3-3.6 2.3z",
  timbre: "M6 4v6M6 14v6M12 4v2M12 10v10M18 4v9M18 17v3M4 12h4M10 8h4M16 15h4",
  loops: "M17 3l3 3-3 3M4 11V9a3 3 0 0 1 3-3h13M7 21l-3-3 3-3M20 13v2a3 3 0 0 1-3 3H4",
  ritmo: "M4 10.5c0-1.7 3.6-3 8-3s8 1.3 8 3-3.6 3-8 3-8-1.3-8-3zM4 10.5V17c0 1.7 3.6 3 8 3s8-1.3 8-3v-6.5M13.5 7.5L20 3.5M8.5 13.3v6.4M15.5 13.3v6.4",
  voz: "M12 3a3 3 0 0 0-3 3v5a3 3 0 0 0 6 0V6a3 3 0 0 0-3-3zM6 11a6 6 0 0 0 12 0M12 17v4",
  presets: "M4 4h7v7H4zM13 4h7v7h-7zM4 13h7v7H4zM13 13h7v7h-7z",
  biblioteca: "M5 4v16M9 4v16M13 5l5 15",
  estudio: "M3 6h9M7 12h12M5 18h8",
  ajustes: "M10 5.4L10.2 3L13.8 3L14 5.4L15.3 5.9L17.1 4.3L19.7 6.9L18.1 8.7L18.6 10L21 10.2L21 13.8L18.6 14L18.1 15.3L19.7 17.1L17.1 19.7L15.3 18.1L14 18.6L13.8 21L10.2 21L10 18.6L8.7 18.1L6.9 19.7L4.3 17.1L5.9 15.3L5.4 14L3 13.8L3 10.2L5.4 10L5.9 8.7L4.3 6.9L6.9 4.3L8.7 5.9zM12 9a3 3 0 1 0 0 6 3 3 0 0 0 0-6z",
  ajuda: "M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18zM9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .8-1 1.7M12 17h.01",
  mais: "M5 12h.01M12 12h.01M19 12h.01",
  anterior: "M14 6l-6 6 6 6", proximo: "M10 6l6 6-6 6", subir: "M6 15l6-6 6 6", descer: "M6 9l6 6 6-6",
  tocar: "M8 5.5v13l10.5-6.5z", pausar: "M8 6.7v10.6M16 6.7v10.6", desfazer: "M8 5L4 9l4 4M4 9h10a6 6 0 0 1 0 12h-3",
  metronomo: "M9.5 3.5h5L19 20.5H5zM6.4 15.5h11.2M12 15.5l5.5-9", afinador: "M8 3.5V9a4 4 0 0 0 8 0V3.5M12 13v7.5",
  pedais: "M6 3.5h12v17H6zM9.5 7.6h.01M14.5 7.6h.01M12 17.2a2.4 2.4 0 1 0 0-4.8 2.4 2.4 0 0 0 0 4.8z",
  plugins: "M9 4.5a2 2 0 0 1 4 0V6h4.5v4.5H19a2 2 0 0 1 0 4h-1.5V19H13v-1.5a2 2 0 0 0-4 0V19H4.5v-4.5H6a2 2 0 0 0 0-4H4.5V6H9z",
  menu: "M4 7h16M4 12h16M4 17h16", voltar: "M10.5 5.5L4 12l6.5 6.5M4 12h16", avancar: "M13.5 5.5L20 12l-6.5 6.5M20 12H4", feedback: "M4 5h16v11.5h-9L6.5 20v-3.5H4zM12 8v3.2M12 13.6h.01",
  contagem: "M12 20.5a7 7 0 1 0 0-14 7 7 0 0 0 0 14zM12 10v3.7M10 3.5h4M12 3.5v3M17.6 7.4l1.6-1.6",
  volume: "M4 9.5v5h3.5L12 18.5v-13L7.5 9.5zM15.5 9.3a4 4 0 0 1 0 5.4M18.2 6.7a8 8 0 0 1 0 10.6", mudo: "M4 9.5v5h3.5L12 18.5v-13L7.5 9.5zM16 9.7l4.6 4.6M20.6 9.7L16 14.3",
  vozMudo: "M9 9.5V11a3 3 0 0 0 4.6 2.5M15 11V6a3 3 0 0 0-5.7-1.3M6 11a6 6 0 0 0 9.3 5M18 11a6 6 0 0 1-.5 2.4M12 17v4M4 3.5l16 16", fone: "M4 15v-3a8 8 0 0 1 16 0v3M4 14h3v6H5.5A1.5 1.5 0 0 1 4 18.5zM20 14h-3v6h1.5a1.5 1.5 0 0 0 1.5-1.5z",
  aparar: "M4 4.5v15M20 4.5v15M8 10.5v3M12 7.5v9M16 9.5v5", aproximar: "M11 18a7 7 0 1 0 0-14 7 7 0 0 0 0 14zM16.5 16.5L21 21M8 11h6M11 8v6", afastar: "M11 18a7 7 0 1 0 0-14 7 7 0 0 0 0 14zM16.5 16.5L21 21M8 11h6",
  exportar: "M12 15V4M8 8l4-4 4 4M5 15v4.5h14V15", importar: "M12 4v11M8 11l4 4 4-4M5 15v4.5h14V15",
  restaurar: "M4.5 5v5h5M4.9 10A7.5 7.5 0 1 1 4.5 13.5", remover: "M5 7h14M10 7V4.5h4V7M7 7l.8 12.5h8.4L17 7M10.5 11v5M13.5 11v5", certo: "M5 12.5l4.5 4.5L19 7.5",
  editar: "M4 20l1-4L16 5l3 3L8 19zM14 7l3 3",
  buscar: "M11 18a7 7 0 1 0 0-14 7 7 0 0 0 0 14zM16.5 16.5L21 21",
  estrela: "M12 4l2.5 5.2 5.7.8-4.1 4 1 5.6-5.1-2.7-5.1 2.7 1-5.6-4.1-4 5.7-.8z",
  somar: "M6 12h12M12 6v12", tirar: "M6 12h12", fechar: "M6 6l12 12M18 6L6 18"
};
export const icone = (nome, e) => `<svg class="ic ic-${nome}" viewBox="0 0 24 24" aria-hidden="true"${e ? ` data-e="${e}"` : ""}><path d="${TRACOS[nome]}"/></svg>`;
export const trocarIcone = (svg, nome) => { svg.firstElementChild.setAttribute("d", TRACOS[nome]); svg.setAttribute("class", "ic ic-" + nome); };
// a marca: ligar que fecha um loop
export const marca = `<svg class="simbolo" viewBox="0 0 100 100" aria-hidden="true"><path class="aro" d="M66 22A33 33 0 1 1 34 22"/><path class="haste" d="M50 10V44"/></svg>`;
