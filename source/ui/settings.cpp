#include "settings.h"

#include <utility>

#include "api/json.h"
#include "cache/sd_cache.h"
#include "platform/worker_thread.h"

namespace ui {

using localization::Language;

namespace {

constexpr const char *kSettingsPath = "settings.json";
constexpr const char *kLanguageKey = "language";
// The music is on until the user stops it.
constexpr const char *kMusicOffKey = "musicOff";
constexpr const char *kSpanishCode = "es";
constexpr const char *kEnglishCode = "en";

// Spanish until the user chooses another one, like in the web app.
Choices readSavedChoices()
{
   std::string savedJson;
   cache::readFile(kSettingsPath, savedJson);
   const json::ValuePointer root = json::parse(savedJson);
   const bool isEnglish = json::readString(root.get(), kLanguageKey) == kEnglishCode;
   return {isEnglish ? Language::English : Language::Spanish,
           !json::readBoolean(root.get(), kMusicOffKey)};
}

void saveChoices(const Choices &choices)
{
   const char *code = choices.language == Language::English ? kEnglishCode : kSpanishCode;
   const json::ValuePointer root(
      json_pack("{s:s, s:b}", kLanguageKey, code, kMusicOffKey, !choices.isMusicOn));
   cache::writeFile(kSettingsPath, json::serialize(root.get()));
}

} // namespace

Settings::Settings()
   : choices(readSavedChoices()),
     writer(&Settings::runWriter, this)
{
}

Settings::~Settings()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      isStopping = true;
   }
   workAvailable.notify_one();
   writer.join();
}

Language Settings::language() const
{
   return choices.language;
}

bool Settings::isMusicOn() const
{
   return choices.isMusicOn;
}

void Settings::toggleLanguage()
{
   choices.language =
      choices.language == Language::Spanish ? Language::English : Language::Spanish;
   save();
}

void Settings::toggleMusic()
{
   choices.isMusicOn = !choices.isMusicOn;
   save();
}

void Settings::save()
{
   {
      std::lock_guard<std::mutex> lock(mutex);
      unsavedChoices = choices;
   }
   workAvailable.notify_one();
}

void Settings::runWriter()
{
   platform::lowerCurrentThreadPriority();

   std::unique_lock<std::mutex> lock(mutex);
   while (true) {
      workAvailable.wait(lock, [&] { return isStopping || unsavedChoices; });
      // A change made right before exiting still has to be saved.
      if (!unsavedChoices) return;

      const Choices takenChoices = *std::exchange(unsavedChoices, std::nullopt);
      lock.unlock();
      saveChoices(takenChoices);
      lock.lock();
   }
}

} // namespace ui
