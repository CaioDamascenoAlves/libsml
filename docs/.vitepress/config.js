export default {
  title: 'libsml',
  // Served from https://caiodamascenoalves.github.io/libsml/ (GitHub Pages).
  base: '/libsml/',
  description: 'High-performance SMILES parser library in C',

  ignoreDeadLinks: false,

  head: [
    ['link', { rel: 'icon', href: '/favicon.ico' }],
    ['meta', { name: 'theme-color', content: '#3eaf7c' }],
    ['meta', { name: 'keywords', content: 'SMILES, parser, cheminformatics, chemistry, C, performance' }]
  ],
  
  locales: {
    root: {
      label: 'English',
      lang: 'en',
      title: 'libsml',
      description: 'High-performance SMILES parser library in C',
      themeConfig: {
        nav: [
          { text: 'Home', link: '/' },
          { text: 'Guide', link: '/getting-started' },
          { text: 'API', link: '/api/reference' },
          { text: 'Examples', link: '/examples/' },
          { text: 'GitHub', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        sidebar: [
          {
            text: 'Introduction',
            items: [
              { text: 'What is libsml?', link: '/' },
              { text: 'Getting Started', link: '/getting-started' },
              { text: 'Installation', link: '/getting-started#installation' }
            ]
          },
          {
            text: 'Guide',
            items: [
              { text: 'Basic Usage', link: '/getting-started#quick-start' },
              { text: 'Error Handling', link: '/getting-started#error-handling' },
              { text: 'Molecular Properties', link: '/guide/molecular-properties' },
              { text: 'Graph Algorithms', link: '/guide/graph-algorithms' },
              { text: 'Accessibility', link: '/guide/accessibility' }
            ]
          },
          {
            text: 'API Reference',
            items: [
              { text: 'Core Functions', link: '/api/reference#core-functions' },
              { text: 'Molecular Properties', link: '/api/properties' },
              { text: 'Error Handling', link: '/api/reference#error-handling' },
              { text: 'Accessibility', link: '/api/reference#accessibility' },
              { text: 'Data Structures', link: '/api/reference#data-structures' }
            ]
          },
          {
            text: 'Examples',
            items: [
              { text: 'Basic Examples', link: '/examples/#basic-usage' },
              { text: 'Error Handling', link: '/examples/#error-handling' },
              { text: 'Batch Processing', link: '/examples/#batch-processing' },
              { text: 'Integration', link: '/examples/#integration' }
            ]
          },
          {
            text: 'Performance',
            items: [
              { text: 'Benchmarks', link: '/benchmarks/performance' },
              { text: 'Hardware Acceleration', link: '/guide/gpu-acceleration' },
              { text: 'Datasets', link: '/benchmarks/datasets' }
            ]
          },
          {
            text: 'Architecture',
            items: [
              { text: 'Design Overview', link: '/architecture/design' },
              { text: 'State of the Art', link: '/architecture/state-of-the-art' }
            ]
          }
        ],
        socialLinks: [
          { icon: 'github', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        footer: {
          message: 'Released under the MIT License.',
          copyright: 'Copyright © 2025 Caio Damasceno Alves'
        }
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
          { text: 'Guia', link: '/pt-BR/getting-started' },
          { text: 'API', link: '/api/reference' },
          { text: 'Exemplos', link: '/examples/' },
          { text: 'GitHub', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        sidebar: [
          {
            text: 'Introdução',
            items: [
              { text: 'O que é libsml?', link: '/pt-BR/' },
              { text: 'Começando', link: '/pt-BR/getting-started' },
              { text: 'Instalação', link: '/pt-BR/getting-started#instalacao' }
            ]
          },
          {
            text: 'Guia',
            items: [
              { text: 'Uso Básico', link: '/pt-BR/getting-started#inicio-rapido' },
              { text: 'Tratamento de Erros', link: '/pt-BR/getting-started#tratamento-de-erros' },
              { text: 'Acessibilidade', link: '/pt-BR/guide/acessibilidade' },
              { text: 'Limitações Conhecidas', link: '/pt-BR/guide/limitacoes' }
            ]
          },
          {
            text: 'Referência da API',
            items: [
              { text: 'Funções Principais', link: '/api/reference#core-functions' },
              { text: 'Propriedades Moleculares', link: '/api/properties' },
              { text: 'Tratamento de Erros', link: '/api/reference#error-handling' },
              { text: 'Acessibilidade', link: '/api/reference#accessibility' },
              { text: 'Estruturas de Dados', link: '/api/reference#data-structures' }
            ]
          },
          {
            text: 'Exemplos',
            items: [
              { text: 'Exemplos Básicos', link: '/examples/#basic-usage' },
              { text: 'Tratamento de Erros', link: '/examples/#error-handling' },
              { text: 'Processamento em Lote', link: '/examples/#batch-processing' },
              { text: 'Integração', link: '/examples/#integration' }
            ]
          },
          {
            text: 'Performance',
            items: [
              { text: 'Benchmarks', link: '/benchmarks/performance' },
              { text: 'Aceleração por Hardware', link: '/guide/gpu-acceleration' },
              { text: 'Datasets', link: '/benchmarks/datasets' }
            ]
          },
          {
            text: 'Arquitetura',
            items: [
              { text: 'Visão Geral', link: '/architecture/design' },
              { text: 'Estado da Arte', link: '/architecture/state-of-the-art' }
            ]
          }
        ],
        socialLinks: [
          { icon: 'github', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        footer: {
          message: 'Liberado sob a Licença MIT.',
          copyright: 'Copyright © 2025 Caio Damasceno Alves'
        },
        docFooter: {
          prev: 'Página anterior',
          next: 'Próxima página'
        },
        outlineTitle: 'Nesta página',
        darkModeSwitchLabel: 'Aparência',
        sidebarMenuLabel: 'Menu',
        returnToTopLabel: 'Voltar ao topo'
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
          { text: 'Guía', link: '/es/getting-started' },
          { text: 'API', link: '/api/reference' },
          { text: 'Ejemplos', link: '/examples/' },
          { text: 'GitHub', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        sidebar: [
          {
            text: 'Introducción',
            items: [
              { text: '¿Qué es libsml?', link: '/es/' },
              { text: 'Comenzando', link: '/es/getting-started' },
              { text: 'Instalación', link: '/es/getting-started#instalacion' }
            ]
          },
          {
            text: 'Guía',
            items: [
              { text: 'Uso Básico', link: '/es/getting-started#inicio-rapido' },
              { text: 'Manejo de Errores', link: '/es/getting-started#manejo-de-errores' },
              { text: 'Accesibilidad', link: '/es/guide/accesibilidad' }
            ]
          },
          {
            text: 'Referencia de API',
            items: [
              { text: 'Funciones Principales', link: '/api/reference#core-functions' },
              { text: 'Propiedades Moleculares', link: '/api/properties' },
              { text: 'Manejo de Errores', link: '/api/reference#error-handling' },
              { text: 'Accesibilidad', link: '/api/reference#accessibility' },
              { text: 'Estructuras de Datos', link: '/api/reference#data-structures' }
            ]
          },
          {
            text: 'Ejemplos',
            items: [
              { text: 'Ejemplos Básicos', link: '/examples/#basic-usage' },
              { text: 'Manejo de Errores', link: '/examples/#error-handling' },
              { text: 'Procesamiento por Lotes', link: '/examples/#batch-processing' },
              { text: 'Integración', link: '/examples/#integration' }
            ]
          },
          {
            text: 'Rendimiento',
            items: [
              { text: 'Benchmarks', link: '/benchmarks/performance' },
              { text: 'Aceleración por Hardware', link: '/guide/gpu-acceleration' },
              { text: 'Datasets', link: '/benchmarks/datasets' }
            ]
          },
          {
            text: 'Arquitectura',
            items: [
              { text: 'Visión General', link: '/architecture/design' },
              { text: 'Estado del Arte', link: '/architecture/state-of-the-art' }
            ]
          }
        ],
        socialLinks: [
          { icon: 'github', link: 'https://github.com/CaioDamascenoAlves/libsml' }
        ],
        footer: {
          message: 'Liberado bajo la Licencia MIT.',
          copyright: 'Copyright © 2025 Caio Damasceno Alves'
        },
        docFooter: {
          prev: 'Página anterior',
          next: 'Próxima página'
        },
        outlineTitle: 'En esta página',
        darkModeSwitchLabel: 'Apariencia',
        sidebarMenuLabel: 'Menú',
        returnToTopLabel: 'Volver arriba'
      }
    }
  }
}
