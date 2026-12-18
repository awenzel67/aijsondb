#ifndef AIJSONDB_BACKEND_COUCH_H
#define AIJSONDB_BACKEND_COUCH_H
#include <map>
#include "aijsondbbackend.hpp"



class BackendCouch : public IBackend
{
	std::string _base_url_couch;
	std::string _data_base;
	std::string _bucket_key;
	const std::string _bucket_key_default = "type";
	//httplib::Client cli;
	bool _forceView;

	size_t _page_start = 0;
	int _page_size = 100;
	std::vector<std::string> _doc_page;

public: BackendCouch(const std::string& base_url_couch,std::string data_base,const std::string& bucket_key="type", bool forceView = false)
{
	_base_url_couch = base_url_couch;
	_data_base = data_base;
	_forceView = forceView;
	_bucket_key = bucket_key;
}
public: virtual bool db_exists(const std::string& name);
public: virtual bool db_remove(const std::string& name);
public: virtual std::string db_name()
{
	return _data_base;
}
public: virtual int db_bucket_count(const std::string& bucket);
public: virtual std::string db_bucket_get(const std::string& bucket, int i, bool& isOK);
public: virtual int db_init();
public: virtual  int save_data(const std::map<std::string, std::vector<std::string>>& jobject_cache);
private: virtual std::string get_couch_talk_design_doc_url();
private: virtual int couch_count_docs();
private: std::string couch_get_doc(int index);
private: std::vector<std::string>  couch_get_doc_page(int start);
private: virtual int couch_count_docs(const std::string& bucket);
private: std::vector<std::string> couch_get_doc_page(const std::string& bucket,int start);
private: std::string couch_get_doc(const std::string& bucket,int index);
private: bool couch_save_doc(const std::string& bucket, const std::string& doc);
private:bool db_create(const std::string& name);
public: virtual void db_clear_cache();
private: virtual void page_reset();
};
#endif