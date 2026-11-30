#include "journal/fcj4_parser.h"

#include <assert.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static const char *opid = "11111111111111111111111111111111";
static const char *actionid = "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";
static const char *actionid2 = "22222222222222222222222222222222";
static const char *actionid3 = "33333333333333333333333333333333";
static const char *actionid4 = "44444444444444444444444444444444";
static const char *digest =
    "0000000000000000000000000000000000000000000000000000000000000000";

static size_t make_valid(char *out, size_t capacity)
{
    size_t used=0U;
#define APPEND(...) do { \
    int n=snprintf(out+used,capacity-used,__VA_ARGS__); \
    assert(n>0 && (size_t)n<capacity-used); \
    used+=(size_t)n; \
} while (0)
    APPEND("FCJ4|BEGIN|1|%s|11|2f746d702f736f75726365|1|2|1|3|REGULAR|1000|1000|384|5|1|2|3|4|9|2f746d702f64657374|1|4|4|64657374|1|5\n",opid);
    APPEND("FCJ4|SEALED|1|%s|9|2e66632d746d702d78|1|6|1000|384|5|%s\n",opid,digest);
    APPEND("FCJ4|MOVE|1|%s|1|STAGED|0\n",opid);
    APPEND("FCJ4|MOVE|1|%s|2|STARTED|0\n",opid);
    APPEND("FCJ4|MOVE|1|%s|3|PUBLISHED|0\n",opid);
    APPEND("FCJ4|MOVE|1|%s|4|COMPLETED|0\n",opid);
    APPEND("FCJ4|ACTION_DEF|1|%s|%s|QUARANTINE_STAGE|QUARANTINE|1|4|1|6|REGULAR|1000|384|5|%s|9|2e66632d746d702d78|7|712d7374616765\n",opid,actionid,digest);
    APPEND("FCJ4|ACTION_DEF|1|%s|%s|QUARANTINE_SOURCE|QUARANTINE|1|2|1|3|REGULAR|1000|384|5|%s|6|736f75726365|8|712d736f75726365\n",opid,actionid2,digest);
    APPEND("FCJ4|ACTION_DEF|1|%s|%s|RETIRE_QUARANTINED_SOURCE|NONE|1|5|1|3|REGULAR|1000|384|5|%s|8|712d736f75726365|0|-\n",opid,actionid3,digest);
    APPEND("FCJ4|ACTION_DEF|1|%s|%s|REMOVE_QUARANTINED_STAGE|NONE|1|5|1|6|REGULAR|1000|384|5|%s|7|712d7374616765|0|-\n",opid,actionid4,digest);
    APPEND("FCJ4|ACTION|1|%s|%s|1|ACTION_PREPARED|0\n",opid,actionid);
    APPEND("FCJ4|ACTION|1|%s|%s|2|ACTION_STARTED|0\n",opid,actionid);
    APPEND("FCJ4|ACTION|1|%s|%s|3|ACTION_APPLIED|0\n",opid,actionid);
    APPEND("FCJ4|ACTION|1|%s|%s|4|ACTION_SYNCED|0\n",opid,actionid);
    APPEND("FCJ4|ACTION|1|%s|%s|5|ACTION_COMPLETED|0\n",opid,actionid);
#undef APPEND
    return used;
}

static void test_valid_complete_replay(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    Fcj4Replay replay;
    Fcj4OperationView view;
    Fcj4ActionView action_view;
    fcj4_replay_init(&replay);
    if (fcj4_replay_parse(bytes,length,&replay)!=0) {
        size_t offset=0U, line_number=0U;
        while (offset<length) {
            const char *newline=memchr(bytes+offset,'\n',length-offset);
            Fcj4Replay prefix;
            assert(newline!=NULL);
            offset=(size_t)(newline-bytes)+1U;
            line_number++;
            fcj4_replay_init(&prefix);
            if (fcj4_replay_parse(bytes,offset,&prefix)!=0) {
                fprintf(stderr,"FCJ4 rejected prefix ending at record %zu (errno=%d)\n",
                        line_number,errno);
                fcj4_replay_destroy(&prefix);
                break;
            }
            fcj4_replay_destroy(&prefix);
        }
        assert(!"valid FCJ4 fixture was rejected");
    }
    assert(replay.count==1U);
    assert(replay.record_count==15U);
    assert(fcj4_replay_operation(&replay,0U,&view)==0);
    assert(strcmp(view.operation_id,opid)==0);
    assert(view.action_count==4U);
    assert(view.move_state==FCJ4_MOVE_COMPLETED);
    assert(strcmp(view.source_path,"/tmp/source")==0);
    assert(strcmp(view.destination_path,"/tmp/dest")==0);
    assert(strcmp(view.destination_basename,"dest")==0);
    assert(strcmp(view.stage_component,".fc-tmp-x")==0);
    assert(strcmp(view.stage_sha256,digest)==0);
    assert(view.source_ino==3U && view.stage_ino==6U);
    assert(fcj4_replay_action(&replay,0U,0U,&action_view)==0);
    assert(strcmp(action_view.action_id,actionid)==0);
    assert(action_view.kind==FCJ4_ACTION_KIND_QUARANTINE_STAGE);
    assert(action_view.target_role==FCJ4_TARGET_QUARANTINE);
    assert(strcmp(action_view.source_component,".fc-tmp-x")==0);
    assert(strcmp(action_view.target_component,"q-stage")==0);
    assert(action_view.state==FCJ4_ACTION_COMPLETED && action_view.sequence==5U);
    assert(fcj4_replay_action(&replay,0U,3U,&action_view)==0);
    assert(action_view.kind==FCJ4_ACTION_KIND_REMOVE_QUARANTINED_STAGE);
    assert(action_view.target_role==FCJ4_TARGET_NONE);
    assert(action_view.target_component==NULL);
    assert(strcmp(action_view.source_component,"q-stage")==0);
    assert(fcj4_replay_action(&replay,0U,4U,&action_view)==-1);
    assert(fcj4_replay_operation(&replay,1U,&view)==-1);
    fcj4_replay_destroy(&replay);
    assert(replay.operations==NULL && replay.count==0U);
}

static void test_all_or_nothing_tail(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    Fcj4Replay replay;
    memcpy(bytes+length,"FCJ4|UNKNOWN|1|x\n",17U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length+17U,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL && replay.count==0U &&
           replay.record_count==0U && replay.capacity==0U);
}

static void test_rejects_truncation_and_empty(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    Fcj4Replay replay;
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length-1U,&replay)==-1);
    assert(errno==EBADMSG);
    errno=0;
    assert(fcj4_replay_parse(bytes,0U,&replay)==-1);
    assert(errno==EBADMSG);
}

static void test_rejects_illegal_move_transition(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    char *started=strstr(bytes,"|1|STAGED|0\n");
    Fcj4Replay replay;
    assert(started!=NULL);
    memcpy(started,"|1|FAILED|1\n",12U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);
}

static void test_rejects_noncanonical_and_unknown(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    char *field=strstr(bytes,"|11|2f746d702f736f75726365");
    Fcj4Replay replay;
    assert(field!=NULL);
    field[1]='0'; /* 11 -> 01: non-canonical decimal with unchanged framing. */
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);

    length=make_valid(bytes,sizeof(bytes));
    field=strstr(bytes,"|11|2f746d702f736f75726365");
    assert(field!=NULL);
    field[5]='F'; /* Uppercase hex is not canonical. */
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);

    {
        const char unknown[]="FCJ4|NOPE|1|x\n";
        errno=0;
        assert(fcj4_replay_parse(unknown,sizeof(unknown)-1U,&replay)==-1);
        assert(errno==EBADMSG);
    }
}



static void replace_all(char *text, const char *from, const char *to)
{
    char *at=text;
    while ((at=strstr(at,from))!=NULL) {
        memcpy(at,to,strlen(from));
        at+=strlen(from);
    }
}

static size_t split_lines(char *text, char **lines, size_t capacity)
{
    size_t count=0U;
    char *start=text;
    for (char *p=text; *p; ++p) {
        if (*p=='\n') {
            *p='\0';
            assert(count<capacity);
            lines[count++]=start;
            start=p+1;
        }
    }
    assert(start[0]=='\0');
    return count;
}

static void append_line(char *out, size_t capacity, size_t *used,
                        const char *line)
{
    int n=snprintf(out+*used,capacity-*used,"%s\n",line);
    assert(n>0 && (size_t)n<capacity-*used);
    *used+=(size_t)n;
}

static void test_interleaved_operations(void)
{
    char first[8192], second[8192], combined[16384];
    char *first_lines[16], *second_lines[16];
    size_t first_length=make_valid(first,sizeof(first));
    size_t second_length=make_valid(second,sizeof(second));
    size_t first_count,second_count,used=0U;
    Fcj4Replay replay;
    Fcj4OperationView view;
    (void)first_length; (void)second_length;
    replace_all(second,opid,"22222222222222222222222222222222");
    first_count=split_lines(first,first_lines,16U);
    second_count=split_lines(second,second_lines,16U);
    assert(first_count==15U && second_count==15U);
    for (size_t i=0U;i<first_count;i++) {
        append_line(combined,sizeof(combined),&used,first_lines[i]);
        append_line(combined,sizeof(combined),&used,second_lines[i]);
    }
    fcj4_replay_init(&replay);
    assert(fcj4_replay_parse(combined,used,&replay)==0);
    assert(replay.count==2U && replay.record_count==30U);
    assert(fcj4_replay_operation(&replay,0U,&view)==0);
    assert(strcmp(view.operation_id,opid)==0 && view.action_count==4U);
    assert(fcj4_replay_operation(&replay,1U,&view)==0);
    assert(strcmp(view.operation_id,"22222222222222222222222222222222")==0);
    assert(view.action_count==4U && view.move_state==FCJ4_MOVE_COMPLETED);
    fcj4_replay_destroy(&replay);
}

static void test_begin_only_and_path_traversal(void)
{
    const char begin_only[]=
        "FCJ4|BEGIN|1|11111111111111111111111111111111|11|2f746d702f736f75726365|1|2|1|3|REGULAR|1000|1000|384|5|1|2|3|4|9|2f746d702f64657374|1|4|4|64657374|1|5\n";
    const char traversal[]=
        "FCJ4|BEGIN|1|11111111111111111111111111111111|12|2f742f2e2e2f736f75726365|1|2|1|3|REGULAR|1000|1000|384|5|1|2|3|4|9|2f746d702f64657374|1|4|4|64657374|1|5\n";
    Fcj4Replay replay;
    Fcj4OperationView view;
    fcj4_replay_init(&replay);
    assert(fcj4_replay_parse(begin_only,sizeof(begin_only)-1U,&replay)==0);
    assert(replay.count==1U && replay.record_count==1U);
    assert(fcj4_replay_operation(&replay,0U,&view)==0);
    assert(view.stage_component==NULL && view.stage_sha256==NULL);
    fcj4_replay_destroy(&replay);

    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(traversal,sizeof(traversal)-1U,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);
}

static void test_rejects_action_identity_mismatch(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    char *record=strstr(bytes,"QUARANTINE_STAGE|QUARANTINE|1|4|1|6|REGULAR");
    Fcj4Replay replay;
    assert(record!=NULL);
    record=strstr(record,"|1|6|REGULAR");
    assert(record!=NULL);
    memcpy(record,"|1|7|REGULAR",12U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);
}

static void test_rejects_action_parent_and_sentinel_mismatch(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    char *record=strstr(bytes,"QUARANTINE_STAGE|QUARANTINE|1|4|");
    Fcj4Replay replay;
    assert(record!=NULL);
    record=strstr(record,"|1|4|");
    assert(record!=NULL);
    memcpy(record,"|1|2|",5U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);

    length=make_valid(bytes,sizeof(bytes));
    record=strstr(bytes,"RETIRE_QUARANTINED_SOURCE|NONE");
    assert(record!=NULL);
    record=strstr(record,"|0|-\n");
    assert(record!=NULL);
    memcpy(record,"|0|0\n",5U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);
}


static void test_rejects_unbound_quarantine_followup(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    char *record=strstr(bytes,"RETIRE_QUARANTINED_SOURCE|NONE");
    Fcj4Replay replay;
    assert(record!=NULL);
    record=strstr(record,"|8|712d736f75726365|0|-");
    assert(record!=NULL);
    memcpy(record,"|8|712d6f7468657273|0|-",23U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);
}


static void test_rejects_stage_device_mismatch(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    char *record=strstr(bytes,"|9|2e66632d746d702d78|1|6|1000");
    Fcj4Replay replay;
    assert(record!=NULL);
    record=strstr(record,"|1|6|1000");
    assert(record!=NULL);
    memcpy(record,"|2|6|1000",9U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);
}

static void test_rejects_action_sequence_and_transition(void)
{
    char bytes[8192];
    size_t length=make_valid(bytes,sizeof(bytes));
    char *record=strstr(bytes,"|2|ACTION_STARTED|0\n");
    Fcj4Replay replay;
    assert(record!=NULL);
    memcpy(record,"|2|ACTION_APPLIED|0\n",20U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);

    length=make_valid(bytes,sizeof(bytes));
    record=strstr(bytes,"|1|ACTION_PREPARED|0\n");
    assert(record!=NULL);
    memcpy(record,"|2|ACTION_PREPARED|0\n",21U);
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(bytes,length,&replay)==-1);
    assert(errno==EBADMSG);
    assert(replay.operations==NULL);
}

static void test_rejects_resource_and_framing_limits(void)
{
    char byte='x';
    char oversized[FCJ4_MAX_LINE_BYTES+1U];
    Fcj4Replay replay;
    fcj4_replay_init(&replay);
    errno=0;
    assert(fcj4_replay_parse(&byte,(size_t)FCJ4_MAX_JOURNAL_BYTES+1U,&replay)==-1);
    assert(errno==E2BIG);

    memset(oversized,'A',sizeof(oversized));
    oversized[sizeof(oversized)-1U]='\n';
    errno=0;
    assert(fcj4_replay_parse(oversized,sizeof(oversized),&replay)==-1);
    assert(errno==E2BIG);

    {
        const char crlf[]="FCJ4|UNKNOWN|1|x\r\n";
        errno=0;
        assert(fcj4_replay_parse(crlf,sizeof(crlf)-1U,&replay)==-1);
        assert(errno==EBADMSG);
    }
}

static void test_replay_growth_boundaries(void)
{
    const size_t counts[] = {8U, 9U, 16U, 17U};
    char bytes[8192];
    for (size_t c = 0; c < sizeof counts / sizeof counts[0]; ++c) {
        size_t used = 0U;
        const size_t count = counts[c];
        for (size_t i = 0; i < count; ++i) {
            int n = snprintf(bytes + used, sizeof(bytes) - used,
                "FCJ4|BEGIN|1|%032x|11|2f746d702f736f75726365|1|2|1|3|REGULAR|1000|1000|384|5|1|2|3|4|9|2f746d702f64657374|1|4|4|64657374|1|5\n",
                (unsigned int)i);
            assert(n > 0 && (size_t)n < sizeof(bytes) - used);
            used += (size_t)n;
        }
        Fcj4Replay replay;
        fcj4_replay_init(&replay);
        assert(fcj4_replay_parse(bytes, used, &replay) == 0);
        assert(replay.count == count && replay.record_count == count);
        assert(replay.capacity == (count <= 8U ? 8U : count <= 16U ? 16U : 32U));
        for (size_t i = 0; i < count; ++i) {
            char id[33];
            Fcj4OperationView view;
            assert(snprintf(id, sizeof(id), "%032x", (unsigned int)i) == 32);
            assert(fcj4_replay_operation(&replay, i, &view) == 0);
            assert(strcmp(view.operation_id, id) == 0);
            assert(strcmp(view.source_path, "/tmp/source") == 0);
            assert(strcmp(view.destination_path, "/tmp/dest") == 0);
            assert(view.action_count == 0U && view.move_state == FCJ4_MOVE_NONE);
        }
        fcj4_replay_destroy(&replay);
        assert(replay.operations == NULL && replay.count == 0U && replay.capacity == 0U);
        assert(used + 2U < sizeof(bytes));
        bytes[used] = 'x';
        bytes[used + 1U] = '\n';
        errno = 0;
        assert(fcj4_replay_parse(bytes, used + 2U, &replay) == -1);
        assert(errno == EBADMSG && replay.operations == NULL && replay.count == 0U &&
               replay.capacity == 0U && replay.record_count == 0U);
        fcj4_replay_destroy(&replay);
    }
    puts("fcj4_replay_growth=PASS counts=8,9,16,17 rollback=4");
}

static void test_declared_source_extent(void)
{
    const uint64_t lengths[] = {0U, 10U, 11U, 12U, PATH_MAX, UINT64_MAX / 2U + 1U, UINT64_MAX};
    char bytes[512];
    for (size_t i = 0; i < sizeof lengths / sizeof lengths[0]; ++i) {
        int n = snprintf(bytes, sizeof(bytes),
            "FCJ4|BEGIN|1|%s|%" PRIu64 "|2f746d702f736f75726365|1|2|1|3|REGULAR|1000|1000|384|5|1|2|3|4|9|2f746d702f64657374|1|4|4|64657374|1|5\n",
            opid, lengths[i]);
        assert(n > 0 && (size_t)n < sizeof(bytes));
        Fcj4Replay replay;
        fcj4_replay_init(&replay);
        errno = 0;
        if (lengths[i] != 11U) {
            assert(fcj4_replay_parse(bytes, (size_t)n, &replay) == -1);
            assert(errno == EBADMSG && replay.operations == NULL && replay.count == 0U &&
                   replay.capacity == 0U && replay.record_count == 0U);
        } else {
            Fcj4OperationView view;
            assert(fcj4_replay_parse(bytes, (size_t)n, &replay) == 0);
            assert(replay.count == 1U && fcj4_replay_operation(&replay, 0U, &view) == 0);
            assert(strcmp(view.source_path, "/tmp/source") == 0);
        }
        fcj4_replay_destroy(&replay);
    }
    puts("fcj4_declared_extent=PASS cases=7");
}

int main(void)
{
    test_declared_source_extent();
    test_replay_growth_boundaries();
    test_valid_complete_replay();
    test_all_or_nothing_tail();
    test_rejects_truncation_and_empty();
    test_rejects_illegal_move_transition();
    test_rejects_noncanonical_and_unknown();
    test_interleaved_operations();
    test_begin_only_and_path_traversal();
    test_rejects_action_identity_mismatch();
    test_rejects_action_parent_and_sentinel_mismatch();
    test_rejects_resource_and_framing_limits();
    test_rejects_stage_device_mismatch();
    test_rejects_action_sequence_and_transition();
    test_rejects_unbound_quarantine_followup();
    puts("FCJ4 parser/replay unit tests passed");
    return 0;
}
