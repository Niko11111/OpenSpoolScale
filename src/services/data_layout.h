#pragma once

// ============================================================
//  THE DATA PARTITION, REGION BY REGION
//
//  The partition labelled "spiffs" (partitions.csv) is not mounted; its
//  owners write raw flash into fixed regions. Every region is listed here,
//  with a fixed offset rather than one summed from the sizes before it: a
//  region that grows must never move another one, because only some of them
//  rebuild themselves when they move. The checks below stop the build when
//  two regions overlap, one is not on a sector, or the fixed part no longer
//  fits the smallest data partition in the field.
//
//  Rebuilt when lost or moved: log, Bambu catalog, tag families (one wrong
//  first key per tag), filament index. Not rebuilt: the climate days and the
//  day being collected - their offsets stay where they are for good.
//
//  The label logos (PR #81, not merged yet) have their region reserved at the
//  end of the smallest partition, so the gap between the fixed regions and
//  them stays free in one piece. A file that writes raw flash outside the
//  regions listed here fails scripts/check.sh (rule 15).
// ============================================================

#define DATA_SECTOR_BYTES            4096UL
// The current table's data partition; devices on the older table have more.
#define DATA_PARTITION_MIN_BYTES     0x3E0000UL

#define DATA_LOG_OFFSET              0x00000UL
#define DATA_LOG_BYTES               (512UL * 1024UL)
#define DATA_BAMBU_CATALOG_OFFSET    0x80000UL
#define DATA_BAMBU_CATALOG_BYTES     (64UL * 1024UL)
#define DATA_TAG_FAMILY_OFFSET       0x90000UL
#define DATA_TAG_FAMILY_BYTES        (16UL * 1024UL)
#define DATA_FILAMENT_INDEX_OFFSET   0x94000UL
#define DATA_FILAMENT_INDEX_BYTES    (32UL * 1024UL)
#define DATA_CLIMATE_DAYS_OFFSET     0x9C000UL
#define DATA_CLIMATE_DAYS_BYTES      (16UL * 1024UL)
#define DATA_CLIMATE_TODAY_OFFSET    0xA0000UL
#define DATA_CLIMATE_TODAY_BYTES     (4UL * 1024UL)
// The auto-tare drift ring (services/drift_watch.cpp): one 4 kB sector of
// correction records, so a power cut loses none of the "week over week" view.
#define DATA_DRIFT_OFFSET            0xA1000UL
#define DATA_DRIFT_BYTES             (4UL * 1024UL)
// Everything above is free up to the logos at the end.
#define DATA_FIXED_END               (DATA_DRIFT_OFFSET + DATA_DRIFT_BYTES)
#define DATA_LABEL_LOGO_BYTES        (256UL * 1024UL)
#define DATA_LABEL_LOGO_OFFSET       (DATA_PARTITION_MIN_BYTES - DATA_LABEL_LOGO_BYTES)

#define DATA_ON_SECTOR(v)            ((v) % DATA_SECTOR_BYTES == 0)
#define DATA_REGION_OK(off, bytes)   (DATA_ON_SECTOR(off) && DATA_ON_SECTOR(bytes) && (bytes) > 0)

static_assert(DATA_REGION_OK(DATA_LOG_OFFSET, DATA_LOG_BYTES), "log region on sectors");
static_assert(DATA_REGION_OK(DATA_BAMBU_CATALOG_OFFSET, DATA_BAMBU_CATALOG_BYTES), "catalog region on sectors");
static_assert(DATA_REGION_OK(DATA_TAG_FAMILY_OFFSET, DATA_TAG_FAMILY_BYTES), "tag family region on sectors");
static_assert(DATA_REGION_OK(DATA_FILAMENT_INDEX_OFFSET, DATA_FILAMENT_INDEX_BYTES), "index region on sectors");
static_assert(DATA_REGION_OK(DATA_CLIMATE_DAYS_OFFSET, DATA_CLIMATE_DAYS_BYTES), "climate days on sectors");
static_assert(DATA_REGION_OK(DATA_CLIMATE_TODAY_OFFSET, DATA_CLIMATE_TODAY_BYTES), "climate today on sectors");
static_assert(DATA_REGION_OK(DATA_DRIFT_OFFSET, DATA_DRIFT_BYTES), "drift ring on sectors");

// In order, each one ends before the next begins.
static_assert(DATA_LOG_OFFSET + DATA_LOG_BYTES <= DATA_BAMBU_CATALOG_OFFSET, "log runs into the catalog");
static_assert(DATA_BAMBU_CATALOG_OFFSET + DATA_BAMBU_CATALOG_BYTES <= DATA_TAG_FAMILY_OFFSET,
              "catalog runs into the tag families");
static_assert(DATA_TAG_FAMILY_OFFSET + DATA_TAG_FAMILY_BYTES <= DATA_FILAMENT_INDEX_OFFSET,
              "tag families run into the filament index");
static_assert(DATA_FILAMENT_INDEX_OFFSET + DATA_FILAMENT_INDEX_BYTES <= DATA_CLIMATE_DAYS_OFFSET,
              "filament index runs into the climate days");
static_assert(DATA_CLIMATE_DAYS_OFFSET + DATA_CLIMATE_DAYS_BYTES <= DATA_CLIMATE_TODAY_OFFSET,
              "climate days run into the day being collected");
static_assert(DATA_CLIMATE_TODAY_OFFSET + DATA_CLIMATE_TODAY_BYTES <= DATA_DRIFT_OFFSET,
              "the climate checkpoint runs into the drift ring");
static_assert(DATA_REGION_OK(DATA_LABEL_LOGO_OFFSET, DATA_LABEL_LOGO_BYTES), "label logos on sectors");
static_assert(DATA_FIXED_END <= DATA_LABEL_LOGO_OFFSET, "the fixed regions run into the label logos");
static_assert(DATA_LABEL_LOGO_OFFSET + DATA_LABEL_LOGO_BYTES <= DATA_PARTITION_MIN_BYTES,
              "the label logos outgrow the data partition");
