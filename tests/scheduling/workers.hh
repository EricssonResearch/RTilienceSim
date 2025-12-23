class Worker {
    std::string name;
    unsigned int cores;
    std::string scheduler;
  public:
    Worker(std::string n): name(n), cores(0), scheduler("default") {};
    friend std::ostream& operator<<(std::ostream& os, const Worker& w);
    const std::string &getName() const {return name;}
    void setCores(unsigned int n) {
      cores = n;
    }
    unsigned int getCores() const {
      return cores;
    }
    void setSched(std::string &s) {
      scheduler = s;
    }
    const std::string &getSched() const {
      return scheduler;
    }
};

class Workers {
    std::vector<Worker *> workers;
    std::map<std::string, std::string> mappings;
    std::map<std::string, std::string> sched_attr;
    std::map<std::string, std::string> cfg_read(std::string fname);
    unsigned int cores_parse(std::string s);
  public:
    Workers() {}
    ~Workers() {
      for (const auto &w : workers) {
        delete w;
      }
    }
    int parse(std::string fname);
    const Worker *getWorker(std::string name)
    {
      if (mappings.find(name) == mappings.end()) {
        return nullptr;
      }
      for (const auto &w : workers) {
        if (w->getName() == mappings[name]) {
          return w;
	}
      }

      return nullptr;
    }
    void display() {
      for (const auto &w : workers) {
        std::cout << *w /*<< " --- " << sched_attr[w->getName()]*/ << std::endl;
      }
    }
    unsigned int size() {
      return workers.size();
    }
    const std::string getSched(const std::string &task) {
      std::string res = std::string("");

      if (sched_attr.find(task) != sched_attr.end()) {
        res = sched_attr[task];
      }

      return res;
    }
};
