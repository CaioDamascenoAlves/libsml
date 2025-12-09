export default {
  title: 'libsml',
  description: 'A minimal SMILES parser library in C',
  
  locales: {
    root: {
      label: 'English',
      lang: 'en',
      title: 'libsml',
      description: 'High-performance SMILES parser library in C',
      themeConfig: {
        nav: [
          { text: 'Home', link: '/' },
          { text: 'Architecture', link: '/architecture/' },
          { text: 'Accessibility', link: '/guide/accessibility' },
          { text: 'GitHub', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        sidebar: [
          {
            text: 'Guide',
            items: [
              { text: 'Introduction', link: '/' },
              { text: 'Getting Started', link: '/getting-started' },
              { text: 'Accessibility', link: '/guide/accessibility' }
            ]
          },
          {
            text: 'Architecture',
            items: [
              { text: 'Design', link: '/architecture/design' },
              { text: 'Parser FSM', link: '/architecture/parser' }
            ]
          }
        ]
      }
    },
    'pt-BR': {
      label: 'Português',
      lang: 'pt-BR',
      title: 'libsml',
      description: 'Biblioteca de parser SMILES de alta performance em C',
      themeConfig: {
        nav: [
          { text: 'Início', link: '/pt-BR/' },
          { text: 'Arquitetura', link: '/pt-BR/architecture/' },
          { text: 'Acessibilidade', link: '/pt-BR/guide/acessibilidade' },
          { text: 'GitHub', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        sidebar: [
          {
            text: 'Guia',
            items: [
              { text: 'Introdução', link: '/pt-BR/' },
              { text: 'Começando', link: '/pt-BR/getting-started' },
              { text: 'Acessibilidade', link: '/pt-BR/guide/acessibilidade' }
            ]
          },
          {
            text: 'Arquitetura',
            items: [
              { text: 'Design', link: '/pt-BR/architecture/design' },
              { text: 'Parser FSM', link: '/pt-BR/architecture/parser' }
            ]
          }
        ]
      }
    },
    es: {
      label: 'Español',
      lang: 'es',
      title: 'libsml',
      description: 'Biblioteca de análisis SMILES de alto rendimiento en C',
      themeConfig: {
        nav: [
          { text: 'Inicio', link: '/es/' },
          { text: 'Arquitectura', link: '/es/architecture/' },
          { text: 'Accesibilidad', link: '/es/guide/accesibilidad' },
          { text: 'GitHub', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        sidebar: [
          {
            text: 'Guía',
            items: [
              { text: 'Introducción', link: '/es/' },
              { text: 'Comenzando', link: '/es/getting-started' },
              { text: 'Accesibilidad', link: '/es/guide/accesibilidad' }
            ]
          },
          {
            text: 'Arquitectura',
            items: [
              { text: 'Diseño', link: '/es/architecture/design' },
              { text: 'Parser FSM', link: '/es/architecture/parser' }
            ]
          }
        ]
      }
    }
  }
}
