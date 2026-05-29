# تعریف لیست ابزارها برای جلوگیری از تکرار کد
set(CDR_TOOLS 
    cdr2svg 
    cdrunzip 
    # folder2cdr 
    cdrconcat
)

foreach(tool ${CDR_TOOLS})
    # ایجاد فایل اجرایی
    add_executable(${tool} ${tool}.c)
    
    # لینک کردن به هدف اصلی (که نامش cdr است، نه libcdr)
    # استفاده از PRIVATE برای مدیریت بهتر وابستگی‌ها
    target_link_libraries(${tool} PRIVATE cdr)
    
    # اضافه کردن مسیرهای Include
    # ما هم پوشه include (برای api) و هم پوشه src (برای فایل‌هایی مثل zip/zip.h) را نیاز داریم
    target_include_directories(${tool} PRIVATE 
        ${PROJECT_SOURCE_DIR}/include
        ${PROJECT_SOURCE_DIR}/src
    )
endforeach()
