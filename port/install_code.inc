/* The first rule in port.toml accepts the 1994 CD image. */
enum { XW_CD_IMAGE = 0 };

/* Use the same requirements for Launch and Install. A directory or the first
 * file copied during an interrupted install does not make an edition playable. */
static unsigned xw_bit(const rule *r)
{
    return r->dest[3] == '8' ? 1u : r->dest[3] == '4' ? 2u : 4u;
}

static int xw_has(const char *dir, const rule *r)
{
    struct stat st;
    char path[PATHLEN + 300];
    if (!strchr(r->pattern, '*')) {
        snprintf(path, sizeof path, "%s/%s", dir, r->pattern);
        return !stat(path, &st) && S_ISREG(st.st_mode) && (!r->sizes || st.st_size == r->sizes[0]);
    }
    DIR *d = opendir(dir);
    if (!d)
        return 0;
    struct dirent *e;
    int found = 0;
    while (!found && (e = readdir(d))) {
        if (fnmatch(r->pattern, e->d_name, FNM_CASEFOLD | FNM_PERIOD))
            continue;
        snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
        found = !stat(path, &st) && S_ISREG(st.st_mode);
    }
    closedir(d);
    return found;
}

unsigned install_openxw_versions(const char *dir)
{
    unsigned mask = 7u;
    char path[PATHLEN];
    snprintf(path, sizeof path, "%s/1994", dir);
    int image = xw_has(path, &OPENXW[XW_CD_IMAGE]);
    for (size_t i = 0; i < sizeof OPENXW / sizeof OPENXW[0]; i++) {
        const rule *r = &OPENXW[i];
        unsigned bit = xw_bit(r);
        if (!r->need || !(mask & bit) || (image && bit == 2u))
            continue;
        snprintf(path, sizeof path, "%s/%s", dir, r->dest);
        if (!xw_has(path, r))
            mask &= ~bit;
    }
    return mask;
}
