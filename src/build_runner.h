#ifndef CANARYD_BUILD_RUNNER_H
#define CANARYD_BUILD_RUNNER_H

/*
    run_build_cmd()    

    Runs build command in given repo path using execlp in shell
    Called by socket_server_run() api in socket_server.c (server side). Runs the
    build command as it is in shell (no security layer since entire pipeline runs locally).

*/
int run_build_cmd(char* repo_path, char* build_cmd, canaryd_build_response_t *resp);

#endif