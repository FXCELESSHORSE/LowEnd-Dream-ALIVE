# Status de Verificação Técnica — LowEnd-Dream-ALIVE

> Princípio: compilou não significa que funcionou; retornou sucesso não significa que integrou.

## 1. Testes unitários isolados

### Memória — xmem.c
Arquivo de teste: `tests/test_xmem.c`

Resultados locais reportados:
- Reserva de espaço virtual de 24 GB.
- Commit de 64 MB e verificações de leitura e escrita.
- Mapeamento compartilhado bidirecional usando APIs de memória do Windows.

Observação: o teste de mapeamento compartilhado não comprova equivalência com o sistema de páginas físicas do Xbox.

### Leitura de pacotes — XCRDAPI.c
Arquivo de teste: `tests/test_xcrdapi.c`

Resultados locais reportados:
- Resolução dos seis símbolos exportados.
- Leitura convencional de 52 bytes.
- Comparação byte a byte com a visão mapeada em memória.
- Verificação de limites e liberação dos recursos.

O pacote utilizado é sintético: `assets/test_pack.xcrd`.

## 2. Automação

- `scripts/run_verified_tests.ps1`: executor dos testes existentes.
- `scripts/check_text_integrity.ps1`: auditoria de integridade dos arquivos de texto.
- `docs/build_manifest.json`: registro de hashes e evidências.

## 3. Integração ainda não comprovada

- Integração conjunta dos módulos de memória e armazenamento.
- Inicialização completa do runtime.
- Compatibilidade da camada gráfica.
- Readback do backbuffer real.
- Sincronização e diagnóstico de objetos COM com `ReportLiveDeviceObjects`.

O estado dos módulos deve distinguir aprovação isolada de integração end-to-end.