// Porta de entrada do jogo (Missão 02 do plano RexLiveless; código próprio).
//
// O RexLiveless decide se o controle vai para o jogo perguntando ao Guide `WantsUIInputMode()` dentro
// do seu próprio __imp__XamInputGetState. O port já tem um mecanismo próprio e mais amplo:
// InputSystem::SetBlockedCallback (rexglue-sdk) consultado pelo SDK antes de entregar teclado/controle
// ao jogo, hoje ligado só a pc::menu::BlocksGameInput() (menu de Configurações de PC e aviso de
// conquistas). Esta porta junta VÁRIAS fontes (menu do port, um Guide futuro, testes) numa resposta
// só, para que o RexLiveless, quando permitido, entre como mais uma fonte em vez de trocar o callback.
//
// Regras:
//   - bloqueia se QUALQUER fonte ativa disser que bloqueia;
//   - uma fonte que lança exceção conta como "não bloqueia" e a falha é contada (nunca congela o
//     controle do jogo por erro de um componente);
//   - BlocksGameInput() é barato e pode ser chamado de qualquer thread a cada quadro/leitura de input;
//   - fontes podem ser adicionadas e removidas de qualquer thread (inclusive de dentro de uma fonte);
//     RemoveSource() de fora de uma consulta garante que a fonte não está rodando ao voltar;
//   - as fontes são chamadas sem nenhuma trava segurada (lista copy-on-write).
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace banjotooie::rexliveless {

using InputSourceHandle = uint64_t;  // 0 = inválido
using InputBlockFn = std::function<bool()>;

class InputGate {
 public:
  struct Stats {
    uint64_t queries = 0;          // chamadas a BlocksGameInput
    uint64_t blocked = 0;          // quantas responderam "bloqueia"
    uint64_t source_failures = 0;  // fontes que lançaram exceção
  };

  InputGate();
  ~InputGate();
  InputGate(const InputGate&) = delete;
  InputGate& operator=(const InputGate&) = delete;

  // Instância do processo (o jogo usa esta; os testes criam as suas). Nunca destruída.
  static InputGate& Instance();

  InputSourceHandle AddSource(std::string name, InputBlockFn fn);
  // Tira a fonte da lista (consultas novas não a chamam mais). Com `wait` (padrão), fora de uma
  // consulta, só volta quando nenhuma chamada dela está em andamento — não segure, ao chamar, uma
  // trava que a própria fonte use. `wait = false` nunca espera.
  bool RemoveSource(InputSourceHandle handle, bool wait = true);
  // Liga/desliga uma fonte sem removê-la (desligada não é consultada).
  bool SetSourceEnabled(InputSourceHandle handle, bool enabled);

  bool BlocksGameInput();
  // Nome das fontes que bloqueiam agora (diagnóstico; consulta as fontes).
  std::vector<std::string> BlockingSources();
  size_t SourceCount() const;
  Stats stats() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace banjotooie::rexliveless
