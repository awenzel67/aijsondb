#include "aijsondbBackendCouchDB.h"
#include <iostream>
#include <cpr/cpr.h>

class MTimer {
	std::chrono::steady_clock::time_point _last_tp;
	long long _total;
public:
	void start()
	{
		_last_tp = std::chrono::steady_clock::now();
	}
	void add_start()
	{
		_last_tp = std::chrono::steady_clock::now();
	}
	long long add_end()
	{
		auto now = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - _last_tp).count();
		_last_tp = now;
		_total += elapsed;
		return elapsed;
	}
	long long total() {
		return _total;
	}
};

MTimer timer_db_bucket_get;
MTimer timer_db_validate;
MTimer timer_db_parse;

bool BackendCouch::db_exists(const std::string& name)
{
    if (this->_base_url_couch.empty())
        return false;
    if (name.empty())
        return false;
    std::string url = _base_url_couch + "/" + name;
    cpr::Response r = cpr::Get(cpr::Url{ url });
    if (r.status_code == 200)
        return true;
    return false;
}

bool BackendCouch::db_create(const std::string& name)
{
	if (this->_base_url_couch.empty())
		return false;
	if (name.empty())
		return false;
	std::string url = _base_url_couch + "/" + name;
	cpr::Response r = cpr::Put(cpr::Url{ url });
	if (r.status_code == 201)
		return true;
	return false;
}

bool BackendCouch::db_remove(const std::string& name)
{
	if (this->_base_url_couch.empty())
		return false;
	if (name.empty())
		return false;
	std::string url = _base_url_couch + "/" + name;
	cpr::Response r = cpr::Delete(cpr::Url{ url });
	if (r.status_code == 200)
		return true;
	return false;
}
void BackendCouch::db_clear_cache()
{
}
const std::string couch_talk_design_doc_id = "_design/couchtalk";
const std::string couch_talk_view_only_docs = "only_docs";
const std::string couch_talk_view_only_docs_array = "only_docs_array";
const std::string couch_talk_view_bucket_docs = "bucket_docs";
const std::string couch_talk_view_bucket_docs_array = "bucket_docs_array";

jsoncons::json db_view(const std::string& bucket_key)
{
	jsoncons::json jview;
	/*
	 "_id": couch_talk_design_doc_id,
  "views": couch_talk_views,
  "language": "javascript"
	*/
	jsoncons::json jcouch_talk_views;

	jsoncons::json jcouch_talk_views_only_docs;
	jcouch_talk_views_only_docs.insert_or_assign("map", "function (doc) { if (!doc._id.startsWith('_design/')) emit(null, 1); }");
	jcouch_talk_views_only_docs.insert_or_assign("reduce", "_count");
	jcouch_talk_views.insert_or_assign(couch_talk_view_only_docs, jcouch_talk_views_only_docs);



	jsoncons::json jcouch_talk_views_only_docs_array;
	jcouch_talk_views_only_docs_array.insert_or_assign("map", "function (doc) { if (!doc._id.startsWith('_design/')) emit(null, 1); }");
	jcouch_talk_views.insert_or_assign(couch_talk_view_only_docs_array, jcouch_talk_views_only_docs_array);



	jsoncons::json jcouch_talk_views_bucket_docs;
	jcouch_talk_views_bucket_docs.insert_or_assign("map", "function (doc) { if (!doc._id.startsWith('_design/')) emit(doc."+bucket_key+", 1); }");
	jcouch_talk_views_bucket_docs.insert_or_assign("reduce", "_count");
	jcouch_talk_views.insert_or_assign(couch_talk_view_bucket_docs, jcouch_talk_views_bucket_docs);



	jsoncons::json jcouch_talk_views_bucket_docs_array;
	jcouch_talk_views_bucket_docs_array.insert_or_assign("map", "function (doc) { if (!doc._id.startsWith('_design/')) emit(doc."+bucket_key+", 1); }");
	jcouch_talk_views.insert_or_assign(couch_talk_view_bucket_docs_array, jcouch_talk_views_bucket_docs_array);

	jview.insert_or_assign("_id", couch_talk_design_doc_id);
	jview.insert_or_assign("views", jcouch_talk_views);
	jview.insert_or_assign("language", "javascript");
	return jview;

}

std::string BackendCouch::get_couch_talk_design_doc_url() {
	return _base_url_couch + "/" + _data_base + "/" + couch_talk_design_doc_id;
}

int BackendCouch::couch_count_docs()
{
	std::string url = get_couch_talk_design_doc_url() + "/_view/only_docs?reduce=true";
	cpr::Response r = cpr::Get(cpr::Url{ url });
	if (r.status_code == 200) {
		jsoncons::json sum = jsoncons::json::parse(r.text);
		if (sum.is_object() && sum.contains("rows"))
		{
			jsoncons::json rows = sum["rows"];
			if (rows.is_array() && rows.size() > 0)
			{
				jsoncons::json res = rows[0];
				if (res.contains("value"))
					return res["value"].as<int64_t>();
			}
		}
	}
	return 0;
}

int BackendCouch::couch_count_docs(const std::string& bucket)
{
	std::string url = get_couch_talk_design_doc_url() + "/_view/"+ couch_talk_view_bucket_docs+"?group=true&reduce=true&key=\""+bucket+"\"";
	cpr::Response r = cpr::Get(cpr::Url{ url });
	if (r.status_code == 200) {
		jsoncons::json sum = jsoncons::json::parse(r.text);
		if (sum.is_object() && sum.contains("rows"))
		{
			jsoncons::json rows = sum["rows"];
			if (rows.is_array() && rows.size() > 0)
			{
				jsoncons::json res = rows[0];
				if (res.contains("value"))
					return res["value"].as<int64_t>();
			}
		}
	}
	return 0;
}

std::string  BackendCouch::couch_get_doc(int index)
{
	std::string url = get_couch_talk_design_doc_url() + "/_view/" + couch_talk_view_only_docs_array + "?skip=" + std::to_string(index) + "&limit=1&include_docs=true";
	cpr::Response r = cpr::Get(cpr::Url{ url });
	if (r.status_code == 200) {
		auto data = jsoncons::json::parse(r.text);
		if (data["rows"].size() > 0) {
			return data["rows"][0]["doc"].to_string();
		}
		else {
			return "";
		}
	}
	else
	{
		return "";
	}
}

std::vector<std::string>  BackendCouch::couch_get_doc_page(int start)
{
	timer_db_bucket_get.add_start();
	std::vector<std::string> ret;
	//std::string url = get_couch_talk_design_doc_url() + "/_view/" + couch_talk_view_only_docs_array + "?skip=" + std::to_string(index) + "&limit=1&include_docs=true";

	std::string url = get_couch_talk_design_doc_url() + "/_view/" + couch_talk_view_only_docs_array + "?skip=" + std::to_string(start) + "&limit="+ std::to_string(_page_size)+"&include_docs=true";
	cpr::Response r = cpr::Get(cpr::Url{ url });
	timer_db_bucket_get.add_end();
	if (r.status_code == 200) {
		timer_db_parse.add_start();
		auto data = jsoncons::json::parse(r.text);
		size_t nrows = data["rows"].size();
		for (size_t irow=0;irow<nrows;irow++) {
			ret.push_back(data["rows"][irow]["doc"].to_string());
		}
		timer_db_parse.add_end();
	}
	return ret;
}

std::string  BackendCouch::couch_get_doc(const std::string& bucket,int index)
{
	timer_db_bucket_get.add_start();
	std::string url = get_couch_talk_design_doc_url() + "/_view/" + couch_talk_view_bucket_docs_array + "?skip=" + std::to_string(index) + "&limit=1&include_docs=true&key=\""+bucket+"\"";
	cpr::Response r = cpr::Get(cpr::Url{ url });
	timer_db_bucket_get.add_end();
	if (r.status_code == 200) {
		auto data = jsoncons::json::parse(r.text);
		if (data["rows"].size() > 0) {
			return data["rows"][0]["doc"].to_string();
		}
		else {
			return "";
		}
	}
	else
	{
		return "";
	}
}

std::vector<std::string>  BackendCouch::couch_get_doc_page(const std::string& bucket,int start)
{
	timer_db_bucket_get.add_start();
	std::vector<std::string> ret;
	//std::string url = get_couch_talk_design_doc_url() + "/_view/" + couch_talk_view_only_docs_array + "?skip=" + std::to_string(start) + "&limit=" + " &include_docs = true";
	std::string url = get_couch_talk_design_doc_url() + "/_view/" + couch_talk_view_bucket_docs_array + "?skip=" + std::to_string(start) + "&limit=" + std::to_string(_page_size) + "&include_docs=true&key=\"" + bucket + "\"";

	cpr::Response r = cpr::Get(cpr::Url{ url });
	timer_db_bucket_get.add_end();
	if (r.status_code == 200) {
		timer_db_parse.add_start();
		auto data = jsoncons::json::parse(r.text);
		size_t nrows = data["rows"].size();
		for (size_t irow = 0; irow < nrows; irow++) {
			ret.push_back(data["rows"][irow]["doc"].to_string());
		}
		timer_db_parse.add_end();
	}
	return ret;
}

bool  BackendCouch::couch_save_doc(const std::string& bucket,const std::string& sdoc)
{
	if (sdoc.empty())
		return false;
	std::string lsdoc(sdoc);
	if (!bucket.empty())
	{
	   jsoncons::json	jdoc = jsoncons::json::parse(sdoc);
	   jdoc.insert_or_assign(_bucket_key, bucket);
	   lsdoc = jdoc.to_string();
	}
	std::string url = _base_url_couch + "/" + _data_base;
	cpr::Response r = cpr::Post(cpr::Url{ url },
		cpr::Body{ lsdoc },
		cpr::Header{ {"Content-Type", "application/json"} }
	);
	if (r.status_code == 201) {
		return true;
	}
	else
	{
		last_error_message = r.text;
		return false;
	}
}

int BackendCouch::db_init() {
	jsoncons::json designDoc;
	jsoncons::json viewCount = db_view(_bucket_key);
	timer_db_bucket_get.start();
	if (!db_exists(_data_base)) {
		last_error_message = "Error opening data file";
		return -1;
	}
	bool isNew = false;
	cpr::Response r = cpr::Get(cpr::Url{ get_couch_talk_design_doc_url() });
	if (r.status_code == 200) {
		designDoc = jsoncons::json::parse(r.text);
		if (_forceView) {
			designDoc.insert_or_assign("views", viewCount["views"]);
		}
	}
	else if (r.status_code == 404) {
		isNew = true;
		designDoc = viewCount;
	}
	if (designDoc.is_object() && designDoc.size() > 0 && (_forceView || isNew)) {
		std::string surl = get_couch_talk_design_doc_url();
		std::string dd = designDoc.to_string();
		auto resUpSert = cpr::Put(cpr::Url(surl),
			cpr::Body{ dd },
			cpr::Header{ {"Content-Type", "application/json"} });
		if (resUpSert.status_code >= 300) {
			last_error_message = resUpSert.text;
			return -1;
		}
	}

	/*
	int i = 0;
	std::string current;
	do {
		current = couch_get_doc(i);
		if (!current.empty()) {

		}
		i++;
	} while (!current.empty());
	return 0;
	*/


	int level = 0;
	int level_array = 0;

	jsoncons::json_decoder<jsoncons::json> decoder;

	if (jobject_cache_schema.size() == 0)
	{
		last_error_message = "Schema empty";
		return -1;
	}

	jsoncons::json schema = jsoncons::json::parse(jobject_cache_schema);
	set_schema_version(schema);
	auto buckets = get_buckets_from_schema(schema);
	std::string current_key;
	if (buckets.size() > 0)
		current_key = buckets[0];

	if (buckets.size() > 1) {
		int x0 = 0;
	}

	//jsoncons::json snew = set_schema_elemnt(schema, "employees");
	//std::string jk=snew.to_string();

	jsoncons::jsonschema::json_schema<jsoncons::json> compiled = jsoncons::jsonschema::make_json_schema(std::move(schema));

	

	for (auto it = buckets.begin(); it != buckets.end(); it++)
	{
		int i = 0;
	    const std::string& current_key=*it;
		page_reset();
		std::string current;
		do {
			bool isOK = false;
		    current = db_bucket_get(current_key,i,isOK);
			if (!current.empty()) {
				jsoncons::json j = jsoncons::json::parse(current);
			    timer_db_validate.add_start();
				auto is_valid = validate_object(current_key, j, compiled, last_error_message);
				timer_db_validate.add_end();
				if (!is_valid)
				{
					return -1;
				}
			}
		i++;
		} while (!current.empty());
    }
	std::cout << "Timer DB Get: " << timer_db_bucket_get.total() << std::endl;
	std::cout << "Timer Validate: " << timer_db_validate.total() << std::endl;
	std::cout << "Timer Parse: " << timer_db_parse.total() << std::endl;
	return 0;
}

void  BackendCouch::page_reset()
{
	_page_start = 0;
	_doc_page.clear();
}

int BackendCouch::db_bucket_count(const std::string& bucket) {
	page_reset();
	if (schema_bucket_total() <= 1)
	{
		return couch_count_docs();
	}
	else
	{
		return couch_count_docs(bucket);
	}
}



std::string BackendCouch::db_bucket_get(const std::string& bucket, int i, bool& isOK) {
	isOK = false;
	bool isInPage = i >= this->_page_start && i < _page_start + this->_doc_page.size();
	bool isAtEnd= this->_doc_page.size()>0 && i >= this->_page_start && i < _page_start + this->_page_size;
	if (!( isInPage || isAtEnd))
	{
		if (i < _page_start)
		{
			if (schema_bucket_total() <= 1)
			{
				auto ret = couch_get_doc(i);
				isOK = !ret.empty();
				return ret;
			}
			else
			{
				auto ret = couch_get_doc(bucket, i);
				isOK = !ret.empty();
				return ret;
			}
		}
		this->_page_start = i / this->_page_size * _page_size;
		if (schema_bucket_total() <= 1)
		{
			auto ret = couch_get_doc_page(this->_page_start);
			this->_doc_page = ret;
			if (this->_doc_page.empty())
			{
				isOK = false;
				return "";
			}
		}
		else
		{
			auto ret = couch_get_doc_page(bucket, i);
			this->_doc_page = ret;
			if (this->_doc_page.empty())
			{
				isOK = false;
				return "";
			}
		}
	}



	if (i >= this->_page_start && i < _page_start+this->_doc_page.size())
	{
		isOK = true;
		return this->_doc_page[i - this->_page_start];
	}
	else if (i >= this->_page_start && i < _page_start + this->_page_size - 1)
	{
		isOK = false;
		return "";
	}
	return "";
}

int BackendCouch::save_data(const std::map<std::string, std::vector<std::string>>& jobject_cache)
{
	if (db_exists(_data_base)) {
		last_error_message = "Database already exists.";
		return -1;
	}

	if (!db_create(_data_base)) {
		last_error_message = "Database could not created.";
		return -1;
	}

	bool empty_buckets = jobject_cache.size() == 1;

	
	for (auto it=jobject_cache.begin();it!=jobject_cache.end();it++)
	{
		std::string bucket;
		if (!empty_buckets)
			bucket = it->first;
		for (auto it_doc = it->second.begin(); it_doc != it->second.end();it_doc++)
		{
			bool res=couch_save_doc(bucket,*it_doc);
			if (!res)
				return -1;
		}
	}

	return 0;
}
