#pragma once

#include "common.h"

namespace i18n {

inline constexpr size_t kLangCount = 4;

enum StrId : uint16_t {
    STR_TAB_MAIN = 0,
    STR_TAB_MONITOR,
    STR_TAB_SETTINGS,
    STR_PILL_APPLYING,
    STR_PILL_MAX_MODE,
    STR_PILL_STANDARD,
    STR_STATUS_READY,
    STR_STATUS_RUNNING,
    STR_STATUS_WARNING,
    STR_STATUS_ERROR,
    STR_ELEV_ADMIN,
    STR_ELEV_USER,

    STR_MAIN_TITLE,
    STR_TEL_FREE_RAM,
    STR_TEL_IN_USE,
    STR_TEL_CPU,
    STR_TEL_PROCESSES,
    STR_CARD_BOOST_TITLE,
    STR_CARD_BOOST_SUB,
    STR_CARD_REVERT_TITLE,
    STR_CARD_REVERT_SUB,
    STR_CARD_SCARLETT_TITLE,
    STR_CARD_SCARLETT_NONE,
    STR_BTN_REOPEN,
    STR_LOG_HEADER,
    STR_LOG_EMPTY,

    STR_MON_TITLE,
    STR_MON_SUB,
    STR_MON_CPU,
    STR_MON_ACTIVE_PROCS,
    STR_MON_RAM,
    STR_MON_DISK,
    STR_MON_DISK_READ_PREFIX,
    STR_MON_DISK_WRITE_PREFIX,
    STR_MON_NETWORK,
    STR_MON_NO_GPU0,
    STR_MON_NO_GPU1,
    STR_MON_OPEN_PROCS,
    STR_MON_CLICK_EXPAND,
    STR_MON_REFRESH,
    STR_MON_COL_PROC,
    STR_MON_COL_RAM,
    STR_MON_SESSION,

    STR_SET_TITLE,
    STR_SET_SUB,
    STR_SET_PATH_LABEL,
    STR_SET_BROWSE,
    STR_SET_CHK_EXPLORER,
    STR_SET_CHK_POWER,
    STR_SET_CHK_SERVICES,
    STR_SET_CHK_TRIM,
    STR_SET_CHK_ANIM,
    STR_SET_CHK_AUTOBOOST,
    STR_SET_CHK_REOPEN,
    STR_SET_CHK_HIGHPRIO,
    STR_SET_LANG_LABEL,
    STR_SET_LANG_NOTE,
    STR_SET_SAVE,
    STR_SET_CANCEL,
    STR_SET_WHITELIST_HINT,
    STR_FILTER_SCRIPTS,
    STR_FILTER_ALL_FILES,

    STR_DLG_BOOST_CONFIRM,
    STR_DLG_WAIT_OP,
    STR_LOG_STARTED_SUFFIX,
    STR_LOG_NO_ADMIN,
    STR_LOG_SAVED,
    STR_LOG_JOB_ERR,

    STR_BOOST_START,
    STR_BOOST_POWER_OK,
    STR_BOOST_POWER_FAIL,
    STR_BOOST_ANIM_OFF,
    STR_BOOST_SERVICES_PAUSED,
    STR_BOOST_PROCS_KILLED,
    STR_BOOST_WS_TRIMMED_1,
    STR_BOOST_WS_TRIMMED_2,
    STR_BOOST_WS_PURGED,
    STR_BOOST_AVAIL_RAM,
    STR_BOOST_ACTIVE,

    STR_REVERT_NOTHING,
    STR_REVERT_START,
    STR_REVERT_POWER_OK,
    STR_REVERT_POWER_FAIL,
    STR_REVERT_ANIM_ON,
    STR_REVERT_SERVICES_1,
    STR_REVERT_EXPLORER,
    STR_REVERT_APPS,
    STR_REVERT_DONE,

    STR_REOPEN_NONE,
    STR_SCARLETT_NO_PATH,
    STR_SCARLETT_NOT_FOUND,
    STR_SCARLETT_FAIL,
    STR_SCARLETT_STARTED,
    STR_SCARLETT_HIGH_PRIO,

    STR_COUNT
};

// Native language labels displayed in the language selector so users can
// always recognize their language regardless of the active UI locale.
inline constexpr const wchar_t* const kLangNativeNames[kLangCount] = {
    L"English",
    L"Español",
    L"Português (BR)",
    L"Français"
};

inline constexpr const wchar_t* const kLangCodes[kLangCount] = {
    L"en",
    L"es",
    L"pt-br",
    L"fr"
};

inline Language ParseLanguageCode(const std::wstring& raw) {
    std::wstring code = ToLowerAscii(TrimStr(raw));
    if (code == L"es" || code == L"es-es" || code == L"es-419") return Language::Es;
    if (code == L"pt-br" || code == L"pt_br" || code == L"pt") return Language::PtBr;
    if (code == L"fr" || code == L"fr-fr") return Language::Fr;
    return Language::En;
}

inline const wchar_t* LanguageCodeOf(Language lang) {
    size_t idx = static_cast<size_t>(lang);
    return (idx < kLangCount) ? kLangCodes[idx] : kLangCodes[0];
}

// Compile-time static localization table: zero heap allocations, O(1) lookup.
// Columns: [0] English (default), [1] Spanish, [2] Portuguese (BR), [3] French.
inline constexpr const wchar_t* const kStrings[STR_COUNT][kLangCount] = {
    // STR_TAB_MAIN
    {L"Dashboard", L"Panel", L"Painel", L"Accueil"},
    // STR_TAB_MONITOR
    {L"Monitor", L"Monitor", L"Monitor", L"Moniteur"},
    // STR_TAB_SETTINGS
    {L"Settings", L"Configuración", L"Configurações", L"Paramètres"},
    // STR_PILL_APPLYING
    {L"APPLYING", L"APLICANDO", L"APLICANDO", L"APPLICATION"},
    // STR_PILL_MAX_MODE
    {L"MAX MODE", L"MODO MÁXIMO", L"MODO MÁXIMO", L"MODE MAX"},
    // STR_PILL_STANDARD
    {L"STANDARD", L"ESTÁNDAR", L"PADRÃO", L"STANDARD"},
    // STR_STATUS_READY
    {L"READY", L"LISTO", L"PRONTO", L"PRÊT"},
    // STR_STATUS_RUNNING
    {L"RUNNING", L"EJECUTANDO", L"EXECUTANDO", L"EN COURS"},
    // STR_STATUS_WARNING
    {L"WARNING", L"ATENCIÓN", L"ATENÇÃO", L"ATTENTION"},
    // STR_STATUS_ERROR
    {L"ERROR", L"ERROR", L"ERRO", L"ERREUR"},
    // STR_ELEV_ADMIN
    {L"administrator", L"administrador", L"administrador", L"administrateur"},
    // STR_ELEV_USER
    {L"standard user", L"sin administrador", L"sem administrador", L"sans administrateur"},

    // STR_MAIN_TITLE
    {L"Performance Control", L"Control de Rendimiento", L"Controle de Desempenho", L"Contrôle des Performances"},
    // STR_TEL_FREE_RAM
    {L"Free RAM: ", L"RAM libre: ", L"RAM livre: ", L"RAM libre : "},
    // STR_TEL_IN_USE
    {L"% used", L"% en uso", L"% em uso", L"% utilisée"},
    // STR_TEL_CPU
    {L"CPU: ", L"CPU: ", L"CPU: ", L"CPU : "},
    // STR_TEL_PROCESSES
    {L"Processes: ", L"Procesos: ", L"Processos: ", L"Processus : "},
    // STR_CARD_BOOST_TITLE
    {L"MAXIMUM PERFORMANCE", L"MÁXIMO RENDIMIENTO", L"MÁXIMO DESEMPENHO", L"PERFORMANCE MAXIMALE"},
    // STR_CARD_BOOST_SUB
    {L"Closes processes, pauses services, and purges RAM + Standby",
     L"Cierra procesos, pausa servicios y purga la RAM + Standby",
     L"Fecha processos, pausa serviços e purga a RAM + Standby",
     L"Ferme les processus, met en pause les services et purge la RAM"},
    // STR_CARD_REVERT_TITLE
    {L"REVERT PERFORMANCE", L"REVERTIR RENDIMIENTO", L"REVERTER DESEMPENHO", L"RÉTABLIR LE SYSTÈME"},
    // STR_CARD_REVERT_SUB
    {L"Restores power plan, animations, services, and Explorer",
     L"Restaura energía, animaciones, servicios y el Explorador",
     L"Restaura energia, animações, serviços e o Explorer",
     L"Restaure l'alimentation, les animations, les services et Explorer"},
    // STR_CARD_SCARLETT_TITLE
    {L"START SCARLETT", L"INICIAR SCARLETT", L"INICIAR SCARLETT", L"LANCER SCARLETT"},
    // STR_CARD_SCARLETT_NONE
    {L"No script configured", L"Ningún script configurado", L"Nenhum script configurado", L"Aucun script configuré"},
    // STR_BTN_REOPEN
    {L"Reopen apps", L"Reabrir aplicaciones", L"Reabrir aplicativos", L"Rouvrir les applis"},
    // STR_LOG_HEADER
    {L"ACTIVITY LOG", L"REGISTRO DE ACTIVIDAD", L"REGISTRO DE ATIVIDADE", L"JOURNAL D'ACTIVITÉ"},
    // STR_LOG_EMPTY
    {L"No activity yet.", L"Sin actividad todavía.", L"Nenhuma atividade ainda.", L"Aucune activité pour le moment."},

    // STR_MON_TITLE
    {L"Performance & Process Monitor",
     L"Monitor de Rendimiento y Procesos",
     L"Monitor de Desempenho & Processos",
     L"Moniteur de Performances et Processus"},
    // STR_MON_SUB
    {L"Real-time native PDH/DXGI telemetry (zero GPU/VRAM overhead).",
     L"Lectura nativa PDH/DXGI en tiempo real (sin consumo de GPU/VRAM).",
     L"Leitura nativa PDH/DXGI em tempo real (sem consumo de GPU/VRAM).",
     L"Télémétrie native PDH/DXGI en temps réel (zéro charge GPU/VRAM)."},
    // STR_MON_CPU
    {L"CPU", L"CPU", L"CPU", L"CPU"},
    // STR_MON_ACTIVE_PROCS
    {L"Active processes: ", L"Procesos activos: ", L"Processos ativos: ", L"Processus actifs : "},
    // STR_MON_RAM
    {L"RAM MEMORY", L"MEMORIA RAM", L"MEMÓRIA RAM", L"MÉMOIRE RAM"},
    // STR_MON_DISK
    {L"DISK (_Total)", L"DISCO (_Total)", L"DISCO (_Total)", L"DISQUE (_Total)"},
    // STR_MON_DISK_READ_PREFIX
    {L"R: ", L"L: ", L"L: ", L"L : "},
    // STR_MON_DISK_WRITE_PREFIX
    {L"W: ", L"E: ", L"G: ", L"É : "},
    // STR_MON_NETWORK
    {L"NETWORK / INTERNET", L"RED / INTERNET", L"REDE / INTERNET", L"RÉSEAU / INTERNET"},
    // STR_MON_NO_GPU0
    {L"No adapter detected", L"Ningún adaptador detectado", L"Nenhum adaptador detectado", L"Aucun adaptateur détecté"},
    // STR_MON_NO_GPU1
    {L"No second dedicated GPU", L"Sin segunda GPU dedicada", L"Sem segunda GPU dedicada", L"Pas de second GPU dédié"},
    // STR_MON_OPEN_PROCS
    {L"OPEN PROCESSES", L"PROCESOS ABIERTOS", L"PROCESSOS ABERTOS", L"PROCESSUS OUVERTS"},
    // STR_MON_CLICK_EXPAND
    {L"Click group to expand", L"Haz clic en el grupo para expandir", L"Clique no grupo para expandir", L"Cliquez sur un groupe pour développer"},
    // STR_MON_REFRESH
    {L"Refresh", L"Actualizar", L"Atualizar", L"Actualiser"},
    // STR_MON_COL_PROC
    {L"PROCESS / INSTANCES", L"PROCESO / INSTANCIAS", L"PROCESSO / INSTÂNCIAS", L"PROCESSUS / INSTANCES"},
    // STR_MON_COL_RAM
    {L"MEMORY (RAM)", L"MEMORIA (RAM)", L"MEMÓRIA (RAM)", L"MÉMOIRE (RAM)"},
    // STR_MON_SESSION
    {L"Session", L"Sesión", L"Sessão", L"Session"},

    // STR_SET_TITLE
    {L"Settings", L"Configuración", L"Configurações", L"Paramètres"},
    // STR_SET_SUB
    {L"Scarlett script location, language, and maximum performance mode behavior.",
     L"Ubicación del script Scarlett, idioma y comportamiento del modo máximo.",
     L"Localização do script Scarlett, idioma e comportamento do modo máximo.",
     L"Emplacement du script Scarlett, langue et options du mode maximal."},
    // STR_SET_PATH_LABEL
    {L"SCARLETT SCRIPT PATH", L"RUTA DEL SCRIPT SCARLETT", L"CAMINHO DO SCRIPT SCARLETT", L"CHEMIN DU SCRIPT SCARLETT"},
    // STR_SET_BROWSE
    {L"Browse...", L"Examinar...", L"Procurar...", L"Parcourir..."},
    // STR_SET_CHK_EXPLORER
    {L"Close Explorer (taskbar)",
     L"Cerrar el Explorador (barra de tareas)",
     L"Fechar o Explorer (barra de tarefas)",
     L"Fermer l'Explorateur (barre des tâches)"},
    // STR_SET_CHK_POWER
    {L"Apply maximum performance power plan",
     L"Aplicar plan de energía de máximo rendimiento",
     L"Aplicar plano de energia máximo",
     L"Activer le mode d'alimentation maximal"},
    // STR_SET_CHK_SERVICES
    {L"Pause resource-heavy services",
     L"Pausar servicios que consumen recursos",
     L"Pausar serviços que consomem recursos",
     L"Mettre en pause les services gourmands"},
    // STR_SET_CHK_TRIM
    {L"Release Working Set and Standby List (NT)",
     L"Liberar Working Set y Standby List (NT)",
     L"Liberar Working Set e Standby List (NT)",
     L"Libérer le Working Set et la Standby List (NT)"},
    // STR_SET_CHK_ANIM
    {L"Disable Windows window animations",
     L"Desactivar animaciones de ventana de Windows",
     L"Desativar animações de janela do Windows",
     L"Désactiver les animations des fenêtres Windows"},
    // STR_SET_CHK_AUTOBOOST
    {L"Enable Maximum Performance when starting Scarlett",
     L"Activar Máximo Rendimiento al iniciar Scarlett",
     L"Ativar Máximo Desempenho ao iniciar o Scarlett",
     L"Activer Performance Maximale au lancement de Scarlett"},
    // STR_SET_CHK_REOPEN
    {L"Reopen user applications on revert",
     L"Reabrir aplicaciones de usuario al revertir",
     L"Reabrir aplicativos de usuário ao reverter",
     L"Rouvrir les applications utilisateur au rétablissement"},
    // STR_SET_CHK_HIGHPRIO
    {L"Launch Scarlett in High Priority (no throttling)",
     L"Iniciar Scarlett en Alta Prioridad (sin throttling)",
     L"Iniciar Scarlett em Alta Prioridade (sem throttling)",
     L"Lancer Scarlett en Haute Priorité (sans throttling)"},
    // STR_SET_LANG_LABEL
    {L"LANGUAGE", L"IDIOMA", L"IDIOMA", L"LANGUE"},
    // STR_SET_LANG_NOTE
    {L"Default: English", L"Predeterminado: English", L"Padrão: English", L"Par défaut : English"},
    // STR_SET_SAVE
    {L"Save", L"Guardar", L"Salvar", L"Enregistrer"},
    // STR_SET_CANCEL
    {L"Cancel", L"Cancelar", L"Cancelar", L"Annuler"},
    // STR_SET_WHITELIST_HINT
    {L"Extra protected processes: add them to scarlett-plus.ini ([protected] whitelist=...).",
     L"Procesos protegidos extra: agrégalos en scarlett-plus.ini ([protected] whitelist=...).",
     L"Processos extras protegidos: adicione em scarlett-plus.ini ([protected] whitelist=...).",
     L"Processus protégés supplémentaires : ajoutez-les dans scarlett-plus.ini ([protected] whitelist=...)."},
    // STR_FILTER_SCRIPTS
    {L"Scripts (*.cmd;*.bat;*.exe)",
     L"Scripts (*.cmd;*.bat;*.exe)",
     L"Scripts (*.cmd;*.bat;*.exe)",
     L"Scripts (*.cmd;*.bat;*.exe)"},
    // STR_FILTER_ALL_FILES
    {L"All files (*.*)", L"Todos los archivos (*.*)", L"Todos os arquivos (*.*)", L"Tous les fichiers (*.*)"},

    // STR_DLG_BOOST_CONFIRM
    {L"Maximum performance mode will CLOSE all open programs, "
     L"including Explorer (if checked), and pause non-essential services.\n\n"
     L"Save your work before continuing. You can revert these changes afterward.\n\n"
     L"Continue?",
     L"El modo de máximo rendimiento CERRARÁ todos los programas abiertos, "
     L"incluido el Explorador (si está marcado), y pausará servicios no esenciales.\n\n"
     L"Guarda tu trabajo antes de continuar. Podrás revertirlo después.\n\n"
     L"¿Continuar?",
     L"O modo de máximo desempenho vai FECHAR todos os programas abertos, "
     L"inclusive o Explorer (se marcado), e pausar serviços não essenciais.\n\n"
     L"Salve seu trabalho antes de continuar. É possível reverter depois.\n\n"
     L"Continuar?",
     L"Le mode performance maximale va FERMER tous les programmes ouverts, "
     L"y compris Explorer (si coché), et suspendre les services non essentiels.\n\n"
     L"Enregistrez votre travail avant de continuer. Vous pourrez tout rétablir ensuite.\n\n"
     L"Continuer ?"},
    // STR_DLG_WAIT_OP
    {L"Please wait for the current operation to finish.",
     L"Espera a que termine la operación actual.",
     L"Aguarde a operação atual terminar.",
     L"Veuillez attendre la fin de l'opération en cours."},
    // STR_LOG_STARTED_SUFFIX
    {L" started.", L" iniciado.", L" iniciado.", L" démarré."},
    // STR_LOG_NO_ADMIN
    {L"No administrator privileges: some actions will fail.",
     L"Sin privilegios de administrador: algunas acciones fallarán.",
     L"Sem privilégios de administrador: algumas ações falharão.",
     L"Sans droits administrateur : certaines actions échoueront."},
    // STR_LOG_SAVED
    {L"Settings saved.", L"Configuración guardada.", L"Configurações salvas.", L"Paramètres enregistrés."},
    // STR_LOG_JOB_ERR
    {L"Failed to start the background task.",
     L"No se pudo iniciar la tarea.",
     L"Não foi possível iniciar a tarefa.",
     L"Impossible de démarrer la tâche."},

    // STR_BOOST_START
    {L"Applying maximum performance mode...",
     L"Aplicando modo de máximo rendimiento...",
     L"Aplicando modo de máximo desempenho...",
     L"Application du mode performance maximale..."},
    // STR_BOOST_POWER_OK
    {L"Power plan: maximum performance enabled.",
     L"Plan de energía: máximo rendimiento activado.",
     L"Plano de energia: máximo desempenho ativado.",
     L"Mode d'alimentation : performance maximale activée."},
    // STR_BOOST_POWER_FAIL
    {L"Power plan: could not be changed.",
     L"Plan de energía: no se pudo cambiar.",
     L"Plano de energia: não foi possível alterar.",
     L"Mode d'alimentation : impossible de modifier."},
    // STR_BOOST_ANIM_OFF
    {L"Windows animations disabled.",
     L"Animaciones de Windows desactivadas.",
     L"Animações do Windows desativadas.",
     L"Animations Windows désactivées."},
    // STR_BOOST_SERVICES_PAUSED
    {L"Services paused in this step: ",
     L"Servicios pausados en este paso: ",
     L"Serviços pausados nesta etapa: ",
     L"Services mis en pause : "},
    // STR_BOOST_PROCS_KILLED
    {L"Processes terminated: ",
     L"Procesos finalizados: ",
     L"Processos encerrados: ",
     L"Processus terminés : "},
    // STR_BOOST_WS_TRIMMED_1
    {L"Working set trimmed on ",
     L"Working set limpiado en ",
     L"Working set limpo em ",
     L"Working set vidé sur "},
    // STR_BOOST_WS_TRIMMED_2
    {L" process(es)",
     L" proceso(s)",
     L" processo(s)",
     L" processus"},
    // STR_BOOST_WS_PURGED
    {L" + NT Standby List purged.",
     L" + Standby List NT purgada.",
     L" + Standby List NT purgada.",
     L" + Standby List NT purgée."},
    // STR_BOOST_AVAIL_RAM
    {L"Available RAM: ",
     L"RAM disponible: ",
     L"RAM disponível: ",
     L"RAM disponible : "},
    // STR_BOOST_ACTIVE
    {L"Maximum performance mode active.",
     L"Modo de máximo rendimiento activo.",
     L"Modo de máximo desempenho ativo.",
     L"Mode performance maximale actif."},

    // STR_REVERT_NOTHING
    {L"Nothing to revert.", L"Nada que revertir.", L"Nada para reverter.", L"Rien à rétablir."},
    // STR_REVERT_START
    {L"Restoring system...", L"Restaurando el sistema...", L"Restaurando o sistema...", L"Restauration du système..."},
    // STR_REVERT_POWER_OK
    {L"Power plan restored.", L"Plan de energía restaurado.", L"Plano de energia restaurado.", L"Mode d'alimentation rétabli."},
    // STR_REVERT_POWER_FAIL
    {L"Power plan: failed to restore.",
     L"Plan de energía: error al restaurar.",
     L"Plano de energia: falha ao restaurar.",
     L"Mode d'alimentation : échec de la restauration."},
    // STR_REVERT_ANIM_ON
    {L"Windows animations restored.",
     L"Animaciones de Windows restauradas.",
     L"Animações do Windows restauradas.",
     L"Animations Windows rétablies."},
    // STR_REVERT_SERVICES_1
    {L"Services restarted: ",
     L"Servicios reactivados: ",
     L"Serviços religados: ",
     L"Services relancés : "},
    // STR_REVERT_EXPLORER
    {L"Explorer restarted.", L"Explorador reiniciado.", L"Explorer reiniciado.", L"Explorer relancé."},
    // STR_REVERT_APPS
    {L"Applications reopened: ",
     L"Aplicaciones reabiertas: ",
     L"Aplicativos reabertos: ",
     L"Applications rouvertes : "},
    // STR_REVERT_DONE
    {L"System restored to default state.",
     L"Sistema restaurado al estado predeterminado.",
     L"Sistema restaurado ao estado padrão.",
     L"Système rétabli à l'état par défaut."},

    // STR_REOPEN_NONE
    {L"No applications to reopen.",
     L"No hay aplicaciones para reabrir.",
     L"Nenhum aplicativo para reabrir.",
     L"Aucune application à rouvrir."},
    // STR_SCARLETT_NO_PATH
    {L"Scarlett script path not configured.",
     L"Ruta del script Scarlett no configurada.",
     L"Caminho do script Scarlett não configurado.",
     L"Chemin du script Scarlett non configuré."},
    // STR_SCARLETT_NOT_FOUND
    {L"File not found: ",
     L"Archivo no encontrado: ",
     L"Arquivo não encontrado: ",
     L"Fichier introuvable : "},
    // STR_SCARLETT_FAIL
    {L"Failed to start Scarlett script.",
     L"Error al iniciar el script Scarlett.",
     L"Falha ao iniciar o script Scarlett.",
     L"Échec du lancement du script Scarlett."},
    // STR_SCARLETT_STARTED
    {L"Scarlett started: ",
     L"Scarlett iniciado: ",
     L"Scarlett iniciado: ",
     L"Scarlett lancé : "},
    // STR_SCARLETT_HIGH_PRIO
    {L" (High Priority)", L" (Alta Prioridad)", L" (Alta Prioridade)", L" (Haute Priorité)"}
};

static_assert(sizeof(kStrings) / sizeof(kStrings[0]) == STR_COUNT, "kStrings size mismatch");

inline const wchar_t* Tr(Language lang, StrId id) {
    size_t l = static_cast<size_t>(lang);
    if (l >= kLangCount) l = 0;
    size_t i = static_cast<size_t>(id);
    if (i >= STR_COUNT) return L"";
    return kStrings[i][l];
}

inline const wchar_t* Tr(StrId id) {
    return Tr(g_cfg.language, id);
}

}  // namespace i18n
