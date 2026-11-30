# MISSAO 02 (plano RexLiveless): camada de compatibilidade PROPRIA do port com o RexLiveless.
# Incluido por banjotooie-recomp/CMakeLists.txt depois de add_executable(banjotooie).
#
# - banjotooie_rexliveless_core: codigo proprio (barramento de conquistas com varios consumidores,
#   porta de entrada, contratos de identidade/XUID, porta de interceptacao de imports, trabalhador
#   assincrono com cancelamento/prazo, armazenamento protegido de credenciais (DPAPI), decodificacao
#   de imagens (WIC) e registro de texturas). Nao contem codigo de terceiros. Linkado no jogo.
# - banjotooie_rexliveless_tests: executavel de testes (fora do build padrao; EXCLUDE_FROM_ALL).
#   Rodar com tools\test_rexliveless_compat.cmd.
# - BANJOTOOIE_ENABLE_REXLIVELESS: integracao dos fontes do RexLiveless. DESLIGADA por padrao e
#   bloqueada: o RexLiveless nao tem licenca publicada (LICENSE_PENDING). As 4 lacunas tecnicas do
#   SDK (G1-G4) foram resolvidas na Missao 03 (docs/rexliveless/missao-03/BUILD_COMPATIBILITY.md).
#   Nada e baixado e nenhum caminho absoluto e usado.

option(BANJOTOOIE_ENABLE_REXLIVELESS
    "Integra os fontes do SolarCookies/RexLiveless (bloqueado: LICENSE_PENDING)" OFF)

set(BANJOTOOIE_RL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src/pc/rexliveless")

if(BANJOTOOIE_ENABLE_REXLIVELESS)
    message(FATAL_ERROR
        "BANJOTOOIE_ENABLE_REXLIVELESS=ON ainda nao e suportado.\n"
        "  - LICENSE_PENDING: o SolarCookies/RexLiveless (ded903c) nao publica licenca; sem permissao\n"
        "    escrita do autor o codigo nao pode ser incorporado nem distribuido.\n"
        "  - As lacunas tecnicas G1-G4 da Missao 02 foram resolvidas no SDK na Missao 03\n"
        "    (docs/rexliveless/missao-03/); o bloqueio que resta e o da licenca.\n"
        "Deixe a opcao em OFF (padrao). O build padrao nao depende do RexLiveless.")
endif()

add_library(banjotooie_rexliveless_core STATIC
    ${BANJOTOOIE_RL_DIR}/core/async_worker.cpp
    ${BANJOTOOIE_RL_DIR}/core/achievement_bus.cpp
    ${BANJOTOOIE_RL_DIR}/core/credential_store.cpp
    ${BANJOTOOIE_RL_DIR}/core/identity_policy.cpp
    ${BANJOTOOIE_RL_DIR}/core/import_gate.cpp
    ${BANJOTOOIE_RL_DIR}/core/input_gate.cpp
    ${BANJOTOOIE_RL_DIR}/graphics/image_decode.cpp
    ${BANJOTOOIE_RL_DIR}/graphics/texture_registry.cpp
    # Missao 03 (G2): implementacao do port do contrato rex::system::AchievementManager do SDK.
    ${BANJOTOOIE_RL_DIR}/glue/achievement_manager_adapter.cpp
)
# PRIVATE (revisao 05): o jogo inclui os cabecalhos como "pc/rexliveless/...", sem nomes genericos
# (core/, graphics/) no caminho de busca do alvo banjotooie.
target_include_directories(banjotooie_rexliveless_core PRIVATE "${BANJOTOOIE_RL_DIR}")
# So os cabecalhos e definicoes do SDK (rex/ui/immediate_drawer.h no registro de texturas).
target_link_libraries(banjotooie_rexliveless_core PUBLIC rex::runtime)
if(WIN32)
    # DPAPI (credenciais), WIC/COM (imagens), BCrypt (SHA-256 dos testes de save).
    target_link_libraries(banjotooie_rexliveless_core PUBLIC crypt32 windowscodecs ole32 bcrypt)
endif()

target_link_libraries(banjotooie PRIVATE banjotooie_rexliveless_core)
# Sonda --probe-rexliveless-compat (so roda quando pedida na linha de comando).
target_sources(banjotooie PRIVATE ${BANJOTOOIE_RL_DIR}/probe/compat_probe.cpp
    ${BANJOTOOIE_RL_DIR}/probe/dialog_probe.cpp)
set_source_files_properties(${BANJOTOOIE_RL_DIR}/probe/compat_probe.cpp
    ${BANJOTOOIE_RL_DIR}/probe/dialog_probe.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${BANJOTOOIE_RL_DIR}")

# Executavel de testes: core + adaptadores (glue) que implementam a forma de API esperada pelo
# RexLiveless (compat_include). compat_include NUNCA entra no alvo banjotooie.
add_executable(banjotooie_rexliveless_tests EXCLUDE_FROM_ALL
    ${BANJOTOOIE_RL_DIR}/tests/test_main.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_achievement_bus.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_achievement_manager.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_async_worker.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_credential_store.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_graphics.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_identity.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_import_gate.cpp
    ${BANJOTOOIE_RL_DIR}/tests/test_input_gate.cpp
    ${BANJOTOOIE_RL_DIR}/glue/achievement_icon_cache_adapter.cpp
)
target_include_directories(banjotooie_rexliveless_tests PRIVATE
    "${BANJOTOOIE_RL_DIR}/compat_include" "${BANJOTOOIE_RL_DIR}/tests" "${BANJOTOOIE_RL_DIR}")
target_link_libraries(banjotooie_rexliveless_tests PRIVATE banjotooie_rexliveless_core)
