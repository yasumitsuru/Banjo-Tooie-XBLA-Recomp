// Barramento de conquistas do port (Missão 02 do plano RexLiveless; código próprio).
//
// Problema que resolve: o SDK do port tem UM único callback de conquista
// (rex::system::xam::SetAchievementWrittenCallback, ponteiro global em xgi_app.cpp). Hoje quem o usa é
// pc::achievements (grava conquistas.txt e mostra o aviso). O RexLiveless quer o mesmo evento para o
// Guide e para o envio online. Em vez de disputar o ponteiro, o port continua dono do callback do SDK e
// REPUBLICA cada conquista neste barramento, que aceita vários consumidores.
//
// Garantias:
//   - Publish() nunca bloqueia a thread que chamou (a thread do jogo): só enfileira. Os consumidores
//     rodam numa thread própria do barramento (AsyncWorker), em ordem de publicação.
//   - A mesma conquista publicada duas vezes na sessão é entregue uma vez só (Duplicates() conta).
//   - Exceção de um consumidor é capturada e contada; os outros consumidores recebem o evento igual.
//   - Unsubscribe() pode ser chamado de qualquer thread, inclusive de dentro de um callback. Fora do
//     callback, ao voltar, garante que aquele consumidor não está rodando e não será mais chamado (não
//     chame segurando uma trava que o próprio consumidor use; Unsubscribe(h, false) nunca espera).
//   - Shutdown(espera) para de aceitar eventos e espera (com prazo) o callback em andamento terminar.
//   - Sem consumidores (build padrão) nada roda: a thread do barramento só nasce no primeiro
//     Subscribe, e um evento publicado sem ninguém inscrito não é enfileirado nem marcado como já
//     visto (conta em `no_consumers`).
//
// Catálogo: o port também registra aqui de onde vem a lista de conquistas (nomes PT-BR, estado e data
// de conquistas.txt) e os bytes dos ícones (imagens do XDBF do jogo). Os adaptadores de
// compatibilidade (glue/) leem só por este cabeçalho, sem depender de pc_achievements.cpp.
#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace banjotooie::rexliveless {

// Uma conquista como o port a conhece (independente de tipos do SDK ou do RexLiveless).
struct AchievementRecord {
  uint32_t id = 0;
  std::string name;                // nome no idioma do jogo (PT-BR no port traduzido)
  std::string description;         // descrição quando obtida
  std::string locked_description;  // descrição enquanto bloqueada
  uint32_t image_id = 0;           // id da imagem no XDBF do jogo (0 = sem imagem)
  uint32_t gamerscore = 0;
  uint32_t flags = 0;
  bool unlocked = false;
  uint64_t unlock_filetime = 0;  // FILETIME UTC (100 ns desde 1601); 0 = bloqueada ou sem data
};

// Evento de conquista obtida.
struct AchievementUnlock {
  uint32_t id = 0;
  uint64_t unlock_filetime = 0;  // FILETIME UTC; 0 = desconhecida
  bool first_time = true;        // false = o jogo informou de novo uma já obtida neste PC
};

using AchievementSubscription = uint64_t;  // 0 = inválida
using AchievementConsumer = std::function<void(const AchievementUnlock&)>;
using AchievementListFn = std::function<std::vector<AchievementRecord>()>;
// Bytes codificados (PNG/JPEG/BMP) da imagem `image_id`, ou nullopt se não houver.
using AchievementImageFn = std::function<std::optional<std::vector<uint8_t>>(uint32_t image_id)>;

class AchievementBus {
 public:
  struct Stats {
    uint64_t published = 0;   // eventos aceitos
    uint64_t duplicates = 0;  // ignorados por já terem sido publicados nesta sessão
    uint64_t rejected = 0;    // recusados (desligado ou fila cheia)
    uint64_t delivered = 0;   // chamadas a consumidores que terminaram sem exceção
    uint64_t consumer_failures = 0;  // chamadas a consumidores que lançaram exceção
    uint64_t no_consumers = 0;       // publicados sem nenhum consumidor inscrito (descartados)
  };

  AchievementBus();
  ~AchievementBus();  // Shutdown(2 s)
  AchievementBus(const AchievementBus&) = delete;
  AchievementBus& operator=(const AchievementBus&) = delete;

  // Instância do processo (o jogo usa esta; os testes criam as suas).
  static AchievementBus& Instance();

  AchievementSubscription Subscribe(AchievementConsumer consumer);
  // true se a inscrição existia. Ver garantias no topo do arquivo.
  bool Unsubscribe(AchievementSubscription handle, bool wait = true);
  size_t SubscriberCount() const;

  // Enfileira o evento para os consumidores. false = duplicado, desligado ou fila cheia. Nunca bloqueia.
  bool Publish(const AchievementUnlock& unlock);

  // Espera até `timeout` todos os eventos já aceitos serem entregues (para testes e diagnóstico).
  // De dentro de um consumidor devolve false na hora (esperaria o próprio evento).
  bool Flush(std::chrono::milliseconds timeout);

  // Para de aceitar eventos; descarta os pendentes; espera o callback em andamento até `wait`.
  // true = a thread do barramento terminou dentro do prazo.
  bool Shutdown(std::chrono::milliseconds wait);
  bool IsShutdown() const;

  // Esquece quais conquistas já foram publicadas (troca de perfil, testes).
  void ResetDuplicates();

  Stats stats() const;

  // Catálogo (ver topo do arquivo). Funções vazias = sem fonte; podem ser trocadas a qualquer momento.
  void SetCatalog(AchievementListFn list, AchievementImageFn image);
  void ClearCatalog();
  // Lista atual (vazia se não houver fonte ou se a fonte lançar exceção). Guardada em cache (o Guide
  // consulta a cada quadro): o cache é descartado por SetCatalog, Publish e InvalidateCatalog; listas
  // vazias (jogo ainda sem a tabela) não são guardadas.
  std::vector<AchievementRecord> ListAchievements() const;
  void InvalidateCatalog();
  std::optional<AchievementRecord> FindAchievement(uint32_t id) const;
  std::optional<std::vector<uint8_t>> AchievementImage(uint32_t image_id) const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace banjotooie::rexliveless
