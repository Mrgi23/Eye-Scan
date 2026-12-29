/*
 * SPDX-License-Identifier: Apache-2.0
 * Copyright (c) 2026 Aleksa Markovic <aleksamarkovic96@outlook.com>
 */
#include "database/Database.hpp"
#include "utility/Logger.hpp"

#include <QUuid>
#include <nlohmann/json.hpp>
#include <opencv2/imgcodecs.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>

namespace
{
  constexpr size_t CODE_ROWS = 8;
  constexpr size_t ROW_BITS = BITSET_SIZE / CODE_ROWS;
  constexpr int MAX_SAMPLES = 16;
  constexpr size_t MIN_VALID_BITS = 512;
  constexpr double NORMALIZATION_BITS = 911.0;
  constexpr double MATCH_THRESHOLD = 0.3;

  std::bitset<BITSET_SIZE> rotate(const std::bitset<BITSET_SIZE>& bits, int samples)
  {
    const size_t shift =
      static_cast<size_t>((samples * 2 % ROW_BITS + ROW_BITS) % ROW_BITS);

    std::bitset<BITSET_SIZE> result;
    for (size_t row = 0; row < CODE_ROWS; ++row)
      for (size_t i = 0; i < ROW_BITS; ++i)
        result[row * ROW_BITS + (i + shift) % ROW_BITS] = bits[row * ROW_BITS + i];
    return result;
  }
} // namespace

namespace db
{
  Database& Database::instance()
  {
    static Database instance;
    return instance;
  }

  types::Status Database::initialize(const fs::path& path)
  {
    if (!m_path.empty())
      return types::Status::SUCCESS;

    if (!fs::exists(path))
      return logger::Warning(
        std::format("Database: Database file does not exist: {}.", path.string())
      );

    m_path = fs::weakly_canonical(path);
    m_people.clear();

    for (const auto& dir : fs::directory_iterator(m_path))
    {
      if (fs::is_directory(dir))
      {
        const auto person = loadPerson(dir);
        if (person.has_value())
          m_people[person->id] = std::move(*person);
      }
    }
    return logger::Info("Database: Database loaded successfully.");
  }

  types::Status Database::deinitialize()
  {
    m_path.clear();
    m_people.clear();
    return logger::Info("Database: Database cleared successfully.");
  }

  types::Status Database::add(const Info& info)
  {
    if (m_path.empty())
      return logger::Warning(
        "Database: Database not initialized. Call initialize first."
      );

    if (info.image.empty())
      return logger::Warning("Database: Image must be provided.");

    Person person;
    if (info.id.has_value())
    {
      if (m_people.find(*info.id) == m_people.end())
        return logger::Warning("Database: Person with the given ID does not exist.");

      person = m_people.at(*info.id);
      if (person.count == MAX_CODES)
        return logger::Warning(
          "Database: Maximum number of codes reached for this person."
        );
    }
    else
    {
      if (!info.firstName.has_value() || !info.lastName.has_value())
        return logger::Warning(
          "Database: First name and last name must be provided for new person."
        );

      person.firstName = *info.firstName;
      person.lastName = *info.lastName;
      person.id = QString("%1%2-%3")
                    .arg(person.firstName[0])
                    .arg(person.lastName[0])
                    .arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
      person.count = 0;
    }

    person.modifiedAt = QDateTime::currentDateTime();

    const fs::path dir = m_path / person.id.toStdString();
    const fs::path image = dir / "images" / std::format("{}.png", person.count);
    person.images[person.count] = QString::fromStdString(image.string());
    person.codes[person.count++] = info.code;

    const QString id = person.id;
    m_people[id] = std::move(person);
    savePerson(dir, m_people.at(id), info.image);
    return logger::Info("Database: Person added successfully.");
  }

  types::Status Database::find(const types::EyeCode& code, types::PersonView& person)
  {
    if (m_path.empty())
      return logger::Warning(
        "Database: Database not initialized. Call initialize first."
      );

    const Person* bestPerson = nullptr;
    double bestDistance = std::numeric_limits<double>::max();
    size_t bestIndex = 0;
    for (const auto& candidate : m_people)
    {
      for (size_t i = 0; i < candidate.second.count; ++i)
      {
        const double distance = Database::distance(candidate.second.codes[i], code);
        if (distance < bestDistance)
        {
          bestDistance = distance;
          bestPerson = &candidate.second;
          bestIndex = i;
        }
      }
    }

    if (!bestPerson || bestDistance > MATCH_THRESHOLD)
      return logger::Warning("Database: Person not found.");

    person = types::PersonView{
      .id = bestPerson->id.toStdString(),
      .firstName = bestPerson->firstName.toStdString(),
      .lastName = bestPerson->lastName.toStdString(),
      .modifiedAt = bestPerson->modifiedAt.toString(Qt::ISODate).toStdString(),
      .count = bestPerson->count,
      .index = bestIndex,
      .image = bestPerson->images[bestIndex].toStdString(),
      .match = 1.0 - bestDistance
    };
    return logger::Info("Database: Person found successfully.");
  }

  double Database::distance(const types::EyeCode& lhs, const types::EyeCode& rhs)
  {
    double best = 1.0;
    for (int samples = -MAX_SAMPLES; samples <= MAX_SAMPLES; ++samples)
    {
      const std::bitset<BITSET_SIZE> valid = lhs.mask & rotate(rhs.mask, samples);
      if (valid.count() < MIN_VALID_BITS)
        continue;

      const std::bitset<BITSET_SIZE> diff =
        (lhs.data ^ rotate(rhs.data, samples)) & valid;
      const double hamming = static_cast<double>(diff.count()) / valid.count();

      const double distance =
        0.5 - (0.5 - hamming) * std::sqrt(valid.count() / NORMALIZATION_BITS);
      best = std::min(best, std::clamp(distance, 0.0, 1.0));
    }
    return best;
  }

  size_t Database::size() const noexcept
  {
    return m_people.size();
  }

  std::optional<Person> Database::loadPerson(const fs::path& dir)
  {
    const auto metadataPath = dir / "metadata.json";
    const auto imagesDir = dir / "images";
    const auto codesDir = dir / "codes";
    if (!fs::exists(metadataPath) || !fs::exists(imagesDir) || !fs::exists(codesDir))
    {
      logger::Warning(std::format(
        "Database: Person metadata, images or codes not found: {}.", dir.string()
      ));
      return std::nullopt;
    }
    std::ifstream stream(metadataPath);
    nlohmann::json json;
    stream >> json;

    Person person;
    person.id = QString::fromStdString(json.at("id").get<std::string>());
    person.firstName =
      QString::fromStdString(json.at("firstName").get<std::string>());
    person.lastName = QString::fromStdString(json.at("lastName").get<std::string>());
    person.modifiedAt = QDateTime::fromString(
      QString::fromStdString(json.at("modifiedAt").get<std::string>()), Qt::ISODate
    );
    person.count = json.at("count").get<size_t>();

    auto load = [&stream](std::bitset<BITSET_SIZE>& bits)
    {
      for (size_t i = 0; i < BITSET_SIZE / 8; ++i)
      {
        uint8_t byte{};
        stream.read(reinterpret_cast<char*>(&byte), sizeof(byte));
        for (size_t bit = 0; bit < 8; ++bit)
          bits[i * 8 + bit] = (byte >> bit) & 1;
      }
    };

    for (size_t i = 0; i < person.count; ++i)
    {
      const auto imagePath = imagesDir / std::format("{}.png", i);
      if (fs::exists(imagePath))
        person.images[i] = QString::fromStdString(imagePath.string());

      const auto codePath = codesDir / std::format("{}.bin", i);
      if (fs::exists(codePath))
      {
        stream.close();
        stream.open(codePath, std::ios::binary);
        load(person.codes[i].data);
        load(person.codes[i].mask);
      }
    }
    return person;
  }

  void Database::savePerson(
    const fs::path& dir, const Person& person, const cv::Mat& image
  )
  {
    fs::create_directories(dir);

    const auto metadataPath = dir / "metadata.json";
    nlohmann::json json;
    json["id"] = person.id.toStdString();
    json["firstName"] = person.firstName.toStdString();
    json["lastName"] = person.lastName.toStdString();
    json["modifiedAt"] = person.modifiedAt.toString(Qt::ISODate).toStdString();
    json["count"] = person.count;
    std::ofstream(metadataPath) << json.dump(2);

    const auto imageDir = dir / "images";
    fs::create_directories(imageDir);
    cv::imwrite(person.images[person.count - 1].toStdString(), image);

    const auto codesDir = dir / "codes";
    fs::create_directories(codesDir);

    const auto codePath = codesDir / std::format("{}.bin", person.count - 1);
    std::ofstream stream(codePath, std::ios::binary);
    auto save = [&stream](const std::bitset<BITSET_SIZE>& bits)
    {
      for (size_t i = 0; i < BITSET_SIZE / 8; ++i)
      {
        uint8_t byte = 0;
        for (size_t bit = 0; bit < 8; ++bit)
          byte |= (bits[i * 8 + bit] << bit);
        stream.write(reinterpret_cast<char*>(&byte), sizeof(byte));
      }
    };
    save(person.codes[person.count - 1].data);
    save(person.codes[person.count - 1].mask);
  }
} // namespace db
