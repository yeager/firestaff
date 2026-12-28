#ifndef FIRESTAFF_CSB_V22_FOCUS_BUDGET_H
#define FIRESTAFF_CSB_V22_FOCUS_BUDGET_H

enum { CSB_V22_FOCUS_CAPACITY = 128, CSB_V22_FOCUS_SAMPLES_PER_SUBJECT = 8 };

/* Share the fixed GPU candidate texture among all potential subjects.
 * A later, nearer subject must still have a chance to establish focus. */
static inline int csb_v22_focus_samples_per_subject(int subjects)
{
    int samples;
    if (subjects <= 0 || subjects > CSB_V22_FOCUS_CAPACITY) return 0;
    samples = CSB_V22_FOCUS_CAPACITY / subjects;
    return samples < CSB_V22_FOCUS_SAMPLES_PER_SUBJECT
        ? samples : CSB_V22_FOCUS_SAMPLES_PER_SUBJECT;
}

#endif
