// SPDX-License-Identifier: GPL-3.0-or-later
// Included inside rd12 after readOnly. The publication writer remains exclusive.
// The reader never retains the caller's stack object after signalling completion.
static pthread_mutex_t lock94=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t work94=PTHREAD_COND_INITIALIZER;
static pthread_cond_t done94=PTHREAD_COND_INITIALIZER;
static pthread_t thread94;
static Reader *pending94;
static bool started94,failed94,stop94;
static void check94(int rc){require(rc==0,"BLOCKED: Alpha094 reader synchronization");}
static void *worker94(void*){
    check94(pthread_mutex_lock(&lock94));
    for(;;){
        while(!pending94 && !stop94)check94(pthread_cond_wait(&work94,&lock94));
        if(stop94)break;
        failed94=readOnly(pending94)!=nullptr;
        pending94=nullptr;
        check94(pthread_cond_signal(&done94));
    }
    check94(pthread_mutex_unlock(&lock94));
    return nullptr;
}
static void *verify94(Reader *reader){
    check94(pthread_mutex_lock(&lock94));
    require(!pending94 && !stop94,"BLOCKED: Alpha094 reader busy");
    if(!started94){
        check94(pthread_create(&thread94,nullptr,worker94,nullptr));
        started94=true;
    }
    pending94=reader;
    check94(pthread_cond_signal(&work94));
    while(pending94)check94(pthread_cond_wait(&done94,&lock94));
    bool failed=failed94;
    check94(pthread_mutex_unlock(&lock94));
    return failed?reader:nullptr;
}
