#include "sd_cache.h"

#include <cstdio>
#include <sys/stat.h>

namespace cache {

namespace {

constexpr const char *kRootFolder = "ux0:data/poochydex";
constexpr mode_t kFolderPermissions = 0777;
constexpr const char *kUnfinishedSuffix = ".tmp";

std::string absolutePath(const std::string &relativePath)
{
   return std::string(kRootFolder) + "/" + relativePath;
}

} // namespace

void initialize()
{
   mkdir(kRootFolder, kFolderPermissions);
   for (const char *folder :
        {kImageFolder, kPokemonFolder, kAbilityFolder, kEvolutionFolder, kCryFolder}) {
      mkdir(absolutePath(folder).c_str(), kFolderPermissions);
   }
}

bool readFile(const std::string &relativePath, std::string &contents, size_t maximumBytes)
{
   FILE *file = std::fopen(absolutePath(relativePath).c_str(), "rb");
   if (!file) return false;

   struct stat fileInfo;
   bool succeeded =
      fstat(fileno(file), &fileInfo) == 0 && (uint64_t)fileInfo.st_size <= maximumBytes;
   if (succeeded) {
      contents.resize(fileInfo.st_size);
      succeeded = std::fread(&contents[0], 1, contents.size(), file) == contents.size();
   }
   std::fclose(file);
   return succeeded;
}

bool writeFile(const std::string &relativePath, const std::string &contents)
{
   const std::string path = absolutePath(relativePath);
   const std::string unfinishedPath = path + kUnfinishedSuffix;
   FILE *file = std::fopen(unfinishedPath.c_str(), "wb");
   if (!file) return false;

   bool succeeded = std::fwrite(contents.data(), 1, contents.size(), file) == contents.size();
   succeeded = std::fclose(file) == 0 && succeeded;
   // The app can be closed at any moment: the file only gets its name when it is complete.
   succeeded = succeeded && std::rename(unfinishedPath.c_str(), path.c_str()) == 0;
   if (!succeeded) std::remove(unfinishedPath.c_str());
   return succeeded;
}

} // namespace cache
