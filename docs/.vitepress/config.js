export default {
  title: 'libsml',
  description: 'A minimal SMILES parser library in C',
  themeConfig: {
    nav: [
      { text: 'Home', link: '/' },
      { text: 'Architecture', link: '/architecture/' },
      { text: 'GitHub', link: 'https://github.com/seu-usuario/libsml' }
    ],
    sidebar: [
      {
        text: 'Guide',
        items: [
          { text: 'Introduction', link: '/' },
          { text: 'Getting Started', link: '/getting-started' }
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
}
