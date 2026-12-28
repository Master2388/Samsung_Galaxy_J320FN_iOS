/* The parts of the mach headers that the samplers need (with the types they use here). */
#ifndef MACH_THREADS_H
#define MACH_THREADS_H
extern uint32_t mach_task_self_;
extern int task_threads(uint32_t, uint32_t **, uint32_t *);
extern int thread_info(uint32_t, uint32_t, void *, uint32_t *);
extern int thread_get_state(uint32_t, int, void *, uint32_t *);
extern int thread_suspend(uint32_t);
extern int thread_resume(uint32_t);
extern int vm_read_overwrite(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t *);
extern int vm_deallocate(uint32_t, uint32_t, uint32_t);
extern int mach_port_deallocate(uint32_t, uint32_t);
extern uint32_t mach_thread_self(void);
extern long _dyld_get_image_vmaddr_slide(uint32_t);
#endif
