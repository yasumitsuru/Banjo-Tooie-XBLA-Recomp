# G4 — `Runtime::FindEmbeddedMetadata()`

## Contrato esperado pelo RexLiveless

`src/guide_games.cpp:357-358`, descrito sem citar o código (o RexLiveless não tem licença publicada): chama
`FindEmbeddedMetadata` com o mesmo nome relativo, testa o resultado como um opcional e copia o conteúdo do
campo `bytes` (ponteiro dos dados e tamanho) para uma string.

Opcional de um objeto com `bytes` (contíguo, `data()`/`size()`), consultado depois de `FindMetadataPath` e
antes do XDBF; o upstream copia os bytes na hora.

## Representação escolhida

```cpp
struct EmbeddedMetadata {
  std::shared_ptr<const std::vector<uint8_t>> storage;  // mantém os bytes vivos
  std::span<const uint8_t> bytes;                       // aponta para storage
};
```

`MetadataRegistry::RegisterEmbedded(name, std::vector<uint8_t>)`, `UnregisterEmbedded`, `ClearEmbedded`,
`FindEmbedded`; `Runtime::FindEmbeddedMetadata(relative) const` delega. Nome validado e normalizado como em G3
(chave sem diferenciar maiúsculas ASCII). Limites: item vazio recusado, ≤ 16 MiB por item, ≤ 64 MiB no total
(substituir o mesmo nome desconta o antigo; uma recusa não muda nada). O resultado continua válido depois de
`Unregister`/`Clear`/substituição/destruição do registro (o `shared_ptr` segura os bytes). Thread-safe.

## Uso no port

**Nenhum metadado é embutido.** A busca devolve `nullopt` e o upstream cai no XDBF do jogo, que o port já
expõe pelo catálogo do barramento (`AchievementBus::AchievementImage`) e o `title_xdbf()` do SDK — com IDs,
strings, idioma (PT-BR na versão traduzida, texto do XEX na global), ícones 64×64 e endianness tratados pelo
próprio SDK (`XdbfWrapper`). Não há metadados fictícios nem arquivos proprietários no repositório.

Alternativas descartadas: registrar as imagens do XDBF como "embutidas" (`icons/<id>.png`) — duplicaria o
fallback que o upstream já faz e copiaria dados do jogo para a memória sem necessidade; embutir arquivos no
executável — não há o que embutir e seriam dados do jogo.

## Testes

| Teste | Resultado |
|---|---|
| Catch2 `metadata_test.cpp` (registrar/achar/substituir/remover; limites 16/64 MiB; nome inválido; bytes válidos após remoção, substituição, `Clear` e destruição; 4 threads) | PASS |
| Sonda `g4_embutidos` (runtime real): `icons/52.png` → `nullopt` (port não embute); item de teste registrado é achado pelo nome em outra caixa (`RL_PROBE/teste.bin`) com os mesmos bytes; depois de removido some, e a cópia segurada continua válida | PASS |
