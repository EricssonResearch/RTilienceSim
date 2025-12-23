#ifndef SERVER_H
#define SERVER_H

class Server : public CPU, public SchedulableEntity
{
  private:
    static int serv_id;
  protected:
    bool active;
    bool hard;
  public:
    char name[16];
    Server(Kernel *k, EventList *l);
    void sethard(void) {hard = true;};
    /* Inherited from SchedulableEntity */
    virtual void action(long long int time, Event *e);
    virtual void dispatch(long long int t);
    virtual void preempt(long long int t);

    /* Inherited from CPU*/
    virtual void dispatch_task(SchedulableEntity *task, long long int t);
    ~Server(void);
};

#endif	/* SERVER_H */
