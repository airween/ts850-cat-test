#include <hamlib/rig.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

// #define RIGPATH "/dev/ttyS5"
#define RIGPATH "/dev/ttyUSB0"

static inline void timespec_diff(struct timespec *a, struct timespec *b, struct timespec *result) {
    result->tv_sec  = a->tv_sec  - b->tv_sec;
    result->tv_nsec = a->tv_nsec - b->tv_nsec;
    if (result->tv_nsec < 0) {
        --result->tv_sec;
        result->tv_nsec += 1000000000L;
    }
}

int main() {

    pthread_mutex_t rig_mutex;
    pthread_mutex_init(&rig_mutex, NULL);
    int retcode;

    RIG *my_rig;
    vfo_t vfo;
    freq_t rigfreq;
    rmode_t rigmode;
    pbwidth_t bwidth;
    int retval;

    struct timespec ts_before, ts_after, ts_diff;

    /*extern int rig_get_vfo(RIG *rig, vfo_t *vfo);
    extern int rig_get_freq(RIG *rig, vfo_t vfo, freq_t *freq);
    extern int rig_get_mode(RIG *rig, vfo_t vfo, rmode_t *mode, pbwidth_t *width);*/

    rig_set_debug(RIG_DEBUG_NONE);
    //rig_set_debug(RIG_DEBUG_TRACE);
    //rig_set_debug(RIG_DEBUG_VERBOSE);

    my_rig = rig_init(RIG_MODEL_TS850);
    if (!my_rig) {
        printf("Invalid parameter, rig_init returns\n");
        return 1;
    }

    strncpy(my_rig->state.rigport.pathname, RIGPATH, strlen(RIGPATH) + 1);
    my_rig->state.rigport.parm.serial.rate = 4800;

//rig_set_debug(RIG_DEBUG_TRACE);

    retcode = rig_open(my_rig);
//sleep(2);
//rig_set_debug(RIG_DEBUG_NONE);

    if (retcode != RIG_OK) {
        printf("rig_open: %s", rigerror(retcode));
        return -1;
    }


    pthread_mutex_lock(&rig_mutex);
    //printf("===> Calling rig_get_vfo()\n");
    //rig_set_vfo(my_rig, RIG_VFO_B);
    retval = rig_get_vfo(my_rig, &vfo); /* initialize RIG_VFO_CURR */
    //printf("===> Finished rig_get_vfo()\n");
    pthread_mutex_unlock(&rig_mutex);

    //if (retval == RIG_OK || retval == -RIG_ENIMPL || retval == -RIG_ENAVAIL) {
    while (retval == RIG_OK || retval == -RIG_ENIMPL || retval == -RIG_ENAVAIL) {
        ts_diff.tv_sec  = 0;
        ts_diff.tv_nsec = 0;
        clock_gettime(CLOCK_REALTIME, &ts_before);

        pthread_mutex_lock(&rig_mutex);
        retval = rig_get_vfo(my_rig, &vfo); /* initialize RIG_VFO_CURR */
        pthread_mutex_unlock(&rig_mutex);

        //rig_set_vfo(my_rig, vfo);
        //printf("===> Calling rig_get_freq()\n");
        retval = rig_get_freq(my_rig, vfo, &rigfreq);
        //printf("===> Finished rig_get_freq()\n");
        pthread_mutex_unlock(&rig_mutex);

        if (retval == RIG_OK) {

            pthread_mutex_lock(&rig_mutex);
            //rig_set_vfo(my_rig, vfo);
            //printf("===> Calling rig_get_mode()\n");
            retval = rig_get_mode(my_rig, vfo, &rigmode, &bwidth);
            //printf("===> Finished rig_get_mode()\n");
            pthread_mutex_unlock(&rig_mutex);

            if (retval != RIG_OK) {
                printf("Invalid response from rig_get_mode()\n");
            }

        }
        clock_gettime(CLOCK_REALTIME, &ts_after);
        timespec_diff(&ts_after, &ts_before, &ts_diff);
        printf("Freq: %f on VFO %d, ela time: %ld.%ld\n", rigfreq, vfo, ts_diff.tv_sec, ts_diff.tv_nsec);
        usleep(200000);
        rigfreq = 0.0;
    }
    //printf("Freq: %f on VFO %d\n", rigfreq, vfo);

    rig_close(my_rig);
    rig_cleanup(my_rig);

    return 0;
}