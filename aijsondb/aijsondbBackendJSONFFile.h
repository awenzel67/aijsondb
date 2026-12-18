#ifndef AIJSONDB_BACKEND_JSONFILE_H
#define AIJSONDB_BACKEND_JSONFILE_H
#include <map>
#include "aijsondbbackend.hpp"
class BackendJsonFile : public IBackend
{
	std::string filename;
	std::map<std::string, std::vector<std::string>> jobject_cache;
public: BackendJsonFile(const std::string& fname)
	{
		filename = fname;
   }
   public: virtual bool db_exists(const std::string& file_path);
   public: virtual bool db_remove(const std::string& name);
   public: virtual std::string db_name()
   {
	return filename;
   }
   public: virtual int db_bucket_count(const std::string& bucket);
   public: virtual std::string db_bucket_get(const std::string& bucket, int i, bool& isOK);
   public: virtual int db_init();
   public: virtual  int save_data(const std::map<std::string, std::vector<std::string>>& jobject_cache);
   public: virtual void db_clear_cache();
};
#endif