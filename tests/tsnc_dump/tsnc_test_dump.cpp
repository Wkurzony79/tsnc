#include <Windows.h>
#include <host/tsnc_shared/tsnc_error.h>

#include <gtest/gtest.h>

TsncReturnCode dumpEnsureDirectory(const char* path);

typedef struct EnsureDirectoryThreadContext
{
    HANDLE         startEvent;
    const char*    path;
    TsncReturnCode result;
} EnsureDirectoryThreadContext;

static DWORD WINAPI ensureDirectoryThread(void* parameter)
{
    EnsureDirectoryThreadContext* context = (EnsureDirectoryThreadContext*)parameter;
    WaitForSingleObject(context->startEvent, INFINITE);
    context->result = dumpEnsureDirectory(context->path);
    return 0;
}

TEST(TsncDumpDirectory, SupportsConcurrentCreators)
{
    char temporaryDirectory[MAX_PATH];
    char outputPath[MAX_PATH];
    ASSERT_NE(GetTempPathA(TSNC_ARRAY_ELEMENT_COUNT(temporaryDirectory), temporaryDirectory), 0u);
    ASSERT_NE(GetTempFileNameA(temporaryDirectory, "tdr", 0, outputPath), 0u);
    ASSERT_TRUE(DeleteFileA(outputPath));

    HANDLE startEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    ASSERT_NE(startEvent, nullptr);
    EnsureDirectoryThreadContext contexts[2] = {
        {startEvent, outputPath, TSNC_OK},
        {startEvent, outputPath, TSNC_OK},
    };
    HANDLE threads[2] = {
        CreateThread(NULL, 0, ensureDirectoryThread, &contexts[0], 0, NULL),
        CreateThread(NULL, 0, ensureDirectoryThread, &contexts[1], 0, NULL),
    };
    ASSERT_NE(threads[0], nullptr);
    ASSERT_NE(threads[1], nullptr);

    ASSERT_TRUE(SetEvent(startEvent));
    ASSERT_EQ(WaitForMultipleObjects(TSNC_ARRAY_ELEMENT_COUNT(threads), threads, TRUE, INFINITE), WAIT_OBJECT_0);
    EXPECT_EQ(contexts[0].result, TSNC_OK);
    EXPECT_EQ(contexts[1].result, TSNC_OK);
    EXPECT_TRUE((GetFileAttributesA(outputPath) & FILE_ATTRIBUTE_DIRECTORY) != 0);

    CloseHandle(threads[0]);
    CloseHandle(threads[1]);
    CloseHandle(startEvent);
    EXPECT_TRUE(RemoveDirectoryA(outputPath));
}

TEST(TsncDumpDirectory, RejectsExistingFile)
{
    char temporaryDirectory[MAX_PATH];
    char outputPath[MAX_PATH];
    ASSERT_NE(GetTempPathA(TSNC_ARRAY_ELEMENT_COUNT(temporaryDirectory), temporaryDirectory), 0u);
    ASSERT_NE(GetTempFileNameA(temporaryDirectory, "tdf", 0, outputPath), 0u);

    EXPECT_EQ(dumpEnsureDirectory(outputPath), TSNC_ERROR_IO);
    EXPECT_TRUE(DeleteFileA(outputPath));
}