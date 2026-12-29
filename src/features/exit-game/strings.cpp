#include "strings.h"
#include <cwchar>

namespace {
using vp::exit_game::strings::Text;
struct Row { const wchar_t* prefix; Text text; };
// Keyed by the start of the locale name; the first match wins, so the specific zh variants come first.
const Row kRows[] = {
    {L"zh-TW", {L"離開遊戲", L"離開遊戲？", L"未儲存的進度將會遺失。", L"是", L"否", {L"地圖", L"遊戲", L"商店", L"說明", L"相片工作室", L"設定"}, L"儲存並離開", L"取消", L"不儲存離開", L"離開前儲存進度，或不儲存直接離開。", L"正在離開遊戲", L"正在儲存進度……", L"無法確認儲存", L"遊戲保持開啟。任務進行中時，遊戲可能拒絕儲存。"}},
    {L"zh-Hant", {L"離開遊戲", L"離開遊戲？", L"未儲存的進度將會遺失。", L"是", L"否", {L"地圖", L"遊戲", L"商店", L"說明", L"相片工作室", L"設定"}, L"儲存並離開", L"取消", L"不儲存離開", L"離開前儲存進度，或不儲存直接離開。", L"正在離開遊戲", L"正在儲存進度……", L"無法確認儲存", L"遊戲保持開啟。任務進行中時，遊戲可能拒絕儲存。"}},
    {L"zh-HK", {L"離開遊戲", L"離開遊戲？", L"未儲存的進度將會遺失。", L"是", L"否", {L"地圖", L"遊戲", L"商店", L"說明", L"相片工作室", L"設定"}, L"儲存並離開", L"取消", L"不儲存離開", L"離開前儲存進度，或不儲存直接離開。", L"正在離開遊戲", L"正在儲存進度……", L"無法確認儲存", L"遊戲保持開啟。任務進行中時，遊戲可能拒絕儲存。"}},
    {L"zh", {L"退出游戏", L"退出游戏？", L"未保存的进度将会丢失。", L"是", L"否", {L"地图", L"游戏", L"商店", L"帮助", L"照片工作室", L"设置"}, L"保存并退出", L"取消", L"不保存退出", L"退出前保存进度，或不保存直接退出。", L"正在退出游戏", L"正在保存进度……", L"无法确认保存", L"游戏保持打开。任务进行中时，游戏可能拒绝保存。"}},
    {L"pt", {L"Sair do jogo", L"Sair do jogo?", L"Qualquer progresso não salvo será perdido.", L"Sim", L"Não", {L"Mapa", L"Jogo", L"Loja", L"Ajuda", L"Estúdio de fotos", L"Configurações"}, L"Salvar e sair", L"Cancelar", L"Sair sem salvar", L"Salve o progresso antes de sair ou saia sem salvar.", L"Saindo do jogo", L"Salvando o progresso...", L"Salvamento não confirmado", L"O jogo continua aberto. Ele pode recusar o salvamento durante uma missão."}},
    {L"es", {L"Salir del juego", L"¿Salir del juego?", L"Se perderá el progreso que no hayas guardado.", L"Sí", L"No", {L"Mapa", L"Juego", L"Tienda", L"Ayuda", L"Estudio de fotos", L"Ajustes"}, L"Guardar y salir", L"Cancelar", L"Salir sin guardar", L"Guarda tu progreso antes de salir o sal sin guardar.", L"Saliendo del juego", L"Guardando el progreso...", L"Guardado sin confirmar", L"El juego sigue abierto. Puede negarse a guardar durante una misión."}},
    {L"fr", {L"Quitter le jeu", L"Quitter le jeu ?", L"Toute progression non sauvegardée sera perdue.", L"Oui", L"Non", {L"Carte", L"Jeu", L"Boutique", L"Aide", L"Studio photo", L"Paramètres"}, L"Sauvegarder et quitter", L"Annuler", L"Quitter sans sauvegarder", L"Sauvegardez votre progression avant de quitter, ou quittez sans sauvegarder.", L"Fermeture du jeu", L"Sauvegarde de la progression...", L"Sauvegarde non confirmée", L"Le jeu reste ouvert. Il peut refuser de sauvegarder pendant une mission."}},
    {L"de", {L"Spiel beenden", L"Spiel beenden?", L"Nicht gespeicherter Fortschritt geht verloren.", L"Ja", L"Nein", {L"Karte", L"Spiel", L"Shop", L"Hilfe", L"Fotostudio", L"Einstellungen"}, L"Speichern und beenden", L"Abbrechen", L"Ohne Speichern beenden", L"Speichere vor dem Beenden deinen Fortschritt oder beende, ohne zu speichern.", L"Spiel wird beendet", L"Fortschritt wird gespeichert ...", L"Speichern nicht bestätigt", L"Das Spiel bleibt geöffnet. Während einer Mission kann es das Speichern ablehnen."}},
    {L"it", {L"Esci dal gioco", L"Uscire dal gioco?", L"I progressi non salvati andranno persi.", L"Sì", L"No", {L"Mappa", L"Gioco", L"Negozio", L"Aiuto", L"Studio fotografico", L"Impostazioni"}, L"Salva ed esci", L"Annulla", L"Esci senza salvare", L"Salva i progressi prima di uscire, oppure esci senza salvare.", L"Uscita dal gioco", L"Salvataggio dei progressi...", L"Salvataggio non confermato", L"Il gioco resta aperto. Durante una missione può rifiutare di salvare."}},
    {L"pl", {L"Wyjdź z gry", L"Wyjść z gry?", L"Niezapisany postęp zostanie utracony.", L"Tak", L"Nie", {L"Mapa", L"Gra", L"Sklep", L"Pomoc", L"Studio fotograficzne", L"Ustawienia"}, L"Zapisz i wyjdź", L"Anuluj", L"Wyjdź bez zapisywania", L"Zapisz postęp przed wyjściem albo wyjdź bez zapisywania.", L"Zamykanie gry", L"Zapisywanie postępu...", L"Nie potwierdzono zapisu", L"Gra pozostaje otwarta. Podczas misji może odmówić zapisu."}},
    {L"ru", {L"Выйти из игры", L"Выйти из игры?", L"Несохранённый прогресс будет потерян.", L"Да", L"Нет", {L"Карта", L"Игра", L"Магазин", L"Помощь", L"Фотостудия", L"Настройки"}, L"Сохранить и выйти", L"Отмена", L"Выйти без сохранения", L"Сохраните прогресс перед выходом или выйдите без сохранения.", L"Выход из игры", L"Сохранение прогресса...", L"Сохранение не подтверждено", L"Игра остаётся открытой. Во время задания она может отказать в сохранении."}},
    {L"tr", {L"Oyundan çık", L"Oyundan çıkılsın mı?", L"Kaydedilmemiş ilerleme kaybolacak.", L"Evet", L"Hayır", {L"Harita", L"Oyun", L"Mağaza", L"Yardım", L"Fotoğraf stüdyosu", L"Ayarlar"}, L"Kaydet ve çık", L"İptal", L"Kaydetmeden çık", L"Çıkmadan önce ilerlemeni kaydet ya da kaydetmeden çık.", L"Oyundan çıkılıyor", L"İlerleme kaydediliyor...", L"Kayıt doğrulanamadı", L"Oyun açık kalıyor. Görev sırasında kaydetmeyi reddedebilir."}},
    {L"ja", {L"ゲームを終了", L"ゲームを終了しますか？", L"保存していない進行状況は失われます。", L"はい", L"いいえ", {L"マップ", L"ゲーム", L"ストア", L"ヘルプ", L"フォトスタジオ", L"設定"}, L"セーブして終了", L"キャンセル", L"セーブせずに終了", L"終了する前に進行状況をセーブするか、セーブせずに終了してください。", L"ゲームを終了しています", L"進行状況をセーブしています……", L"セーブを確認できません", L"ゲームは開いたままです。ミッション中はセーブできない場合があります。"}},
    {L"ko", {L"게임 종료", L"게임을 종료하시겠습니까?", L"저장하지 않은 진행 상황은 사라집니다.", L"예", L"아니요", {L"지도", L"게임", L"상점", L"도움말", L"포토 스튜디오", L"설정"}, L"저장 후 종료", L"취소", L"저장하지 않고 종료", L"종료하기 전에 진행 상황을 저장하거나, 저장하지 않고 종료하세요.", L"게임 종료 중", L"진행 상황 저장 중...", L"저장을 확인할 수 없습니다", L"게임은 계속 열려 있습니다. 임무 중에는 저장이 거부될 수 있습니다."}},
};
const Text kEnglish = {L"Exit game", L"Exit game?", L"Any progress you haven't saved will be lost.", L"Yes", L"No", {L"Map", L"Game", L"Store", L"Help", L"Photo Studio", L"Settings"}, L"Save and quit", L"Cancel", L"Quit without saving", L"Save your progress before exiting, or quit without saving.", L"Exiting game", L"Saving your progress...", L"Save not confirmed", L"The game stays open. It may refuse to save during a mission."};
}  // namespace

namespace vp::exit_game::strings {
const Text& get(const wchar_t* locale) {
    for (const Row& r : kRows)
        if (!_wcsnicmp(locale, r.prefix, wcslen(r.prefix))) return r.text;
    return kEnglish;
}
}  // namespace vp::exit_game::strings
