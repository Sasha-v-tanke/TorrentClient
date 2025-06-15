#include <iostream>
#include <filesystem>
#include <system_error>
#include <fstream>
#include "logger.h"
#include "torrent_file.h"
#include "tracker.h"
#include "piece_storage.h"
#include "producer.h"
#include "rated_list.h"

namespace fs = std::filesystem;

int RunDownload(const std::string &output_directory, const std::string &torrent_file, size_t thread_count = 1);

/**
 * Проверяет, можно ли использовать указанную папку для загрузки
 * @param path Путь к папке
 * @param create_if_not_exist Пытаться создать папку, если её нет
 * @return std::error_code с кодом ошибки (0 если проверка пройдена)
 */
std::error_code PrepareDirectory(const fs::path &path, bool create_if_not_exist = true);

std::string RandomString(size_t length);