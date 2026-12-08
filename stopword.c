/* =====================================================================
 *  stopword.c  ---  英文停用词表与查找
 *
 *  词表按字母序排列只是为了好读、好维护；查找用顺序扫描，
 *  因为单篇几千词、表只有一百来条，总比较次数在百万级以内，
 *  实测对运行时间没有可感知的影响。
 * ===================================================================== */
#include "common.h"
#include "stopword.h"

static const char *STOPWORDS[] = {
    "a", "about", "above", "after", "again", "against", "all", "also",
    "am", "an", "and", "any", "are", "as", "at",
    "be", "because", "been", "before", "being", "below", "between", "both",
    "but", "by",
    "can", "could",
    "did", "do", "does", "doing", "down", "during",
    "each",
    "few", "for", "from", "further",
    "had", "has", "have", "having", "he", "her", "here", "hers", "him",
    "his", "how",
    "i", "if", "in", "into", "is", "it", "its", "itself",
    "just",
    "me", "more", "most", "my",
    "no", "nor", "not", "now",
    "of", "off", "on", "once", "only", "or", "other", "our", "ours", "out",
    "over", "own",
    "same", "she", "should", "so", "some", "such",
    "than", "that", "the", "their", "theirs", "them", "then", "there",
    "these", "they", "this", "those", "through", "to", "too",
    "under", "until", "up",
    "very",
    "was", "we", "were", "what", "when", "where", "which", "while", "who",
    "whom", "why", "will", "with", "would",
    "you", "your", "yours",
    "s", "t"
};

static const int STOPWORD_N =
    (int)(sizeof STOPWORDS / sizeof STOPWORDS[0]);

int stopwordCount(void)
{
    return STOPWORD_N;
}

int isStopword(const char *word)
{
    if (word == NULL || word[0] == '\0') return 0;

    for (int i = 0; i < STOPWORD_N; i++) {
        if (strcmp(word, STOPWORDS[i]) == 0) {
            return 1;
        }
    }
    return 0;
}
