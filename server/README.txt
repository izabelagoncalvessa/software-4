Protótipo SaaS (opcional):
- Ideia: expor o engine via pybind11/Flask.
- Próximos passos:
  1) Criar binding C++->Python (pybind11) de otpcb::simple_segment.
  2) Flask endpoint POST /process (imagem + seeds) -> retorna PNG/JSON.
  3) Frontend web (canvas) para enviar sementes e visualizar overlay.
